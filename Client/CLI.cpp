#include "CLI.h"
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <stdexcept>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <poll.h>
#include <readline/readline.h>
#include <readline/history.h>

using namespace std;

static bool readlineActive = false;
static std::string latestInput;

static void stopReadline() {
    if (readlineActive) {
        rl_callback_handler_remove();
        readlineActive = false;
    }
}

// readline callback when a full line is ready
static void handleLine(char* line) {
    // Wait for the command's response before displaying the next prompt.
    stopReadline();
    if (!line) {
        latestInput = "exit";  // treat Ctrl+D as exit
        return;
    }
    latestInput = line;
    if (!latestInput.empty()) add_history(line);
    std::free(line);
}

static void startReadline(const std::string& prompt) {
    if (readlineActive) return;
    std::cout.flush();
    rl_callback_handler_install(prompt.c_str(), handleLine);
    readlineActive = true;
}

// Simple helper to trim whitespace
static std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\n\r\f\v");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r\f\v");
    return s.substr(start, end - start + 1);
}

static void printHelp() {
    cout << "Usage: ./bin/my_redis_cli [-h host] [-p port] [command arguments...]\n"
         << "Default endpoint: 127.0.0.1:6379\n"
         << "Examples: PING, SET greeting \"Hello World\", GET greeting\n"
         << "          RPUSH names Alice Bob, LRANGE names 0 -1\n"
         << "          HSET user:1 name Alice, HGET user:1 name\n"
         << "          SUBSCRIBE news, PUBLISH news hello (in another terminal)\n"
         << "Type exit or quit to leave a subscription or the prompt.\n";
}

CLI::CLI(const string& host, int port)
    : host(host), port(port), redisClient(host, port) {}

static bool isSubscribe(const vector<string>& args) {
    string cmd = args[0];
    transform(cmd.begin(), cmd.end(), cmd.begin(), [](unsigned char c) { return toupper(c); });
    return cmd == "SUBSCRIBE";
}

// Both the normal prompt and Pub/Sub need to notice a closed connection.
static void waitForInput(pollfd fds[]) {
    int result;
    do {
        result = poll(fds, 2, -1);
    } while (result < 0 && errno == EINTR);
    if (result < 0) throw runtime_error("Poll failed.");
    if (fds[1].revents & (POLLERR | POLLNVAL))
        throw runtime_error("Redis connection lost.");
    if ((fds[1].revents & POLLHUP) && !(fds[1].revents & POLLIN))
        throw runtime_error("Redis server closed the connection.");
    if (fds[0].revents & (POLLERR | POLLNVAL))
        throw runtime_error("Terminal input failed.");
}

bool CLI::run(const vector<string>& commandArgs) {
    if (!redisClient.connectToServer()) return false;

    bool success = true;
    try {
        if (commandArgs.empty()) interactiveMode();
        else if (isSubscribe(commandArgs)) success = handleSubscription(commandArgs);
        else success = executeCommand(commandArgs);
    } catch (const exception& e) {
        cerr << "(Error) " << e.what() << "\n";
        success = false;
    }
    stopReadline();
    redisClient.disconnect();
    return success;
}

void CLI::interactiveMode() {
    cout << "Connected to Redis at " << host << ":" << port << "\n";
    const string prompt = host + ":" + to_string(port) + "> ";
    int sockfd = redisClient.getsocketId();
    pollfd fds[2] = {{STDIN_FILENO, POLLIN, 0}, {sockfd, POLLIN, 0}};

    while (true) {
        startReadline(prompt);
        waitForInput(fds);
        if (fds[1].revents & POLLIN) {
            // Consume unexpected replies instead of repeatedly peeking at the same bytes.
            auto reply = ResponseParser::readReply(sockfd);
            cout << reply.toString() << endl;
        }
        if (fds[0].revents & (POLLIN | POLLHUP)) rl_callback_read_char();
        if (readlineActive) continue;

        string line = trim(latestInput);
        if (line == "quit" || line == "exit") {
            cout << "Goodbye.\n";
            break;
        }
        if (line == "help") {
            printHelp();
            continue;
        }

        vector<string> args;
        try {
            args = CommandHandler::splitArgs(line);
        } catch (const invalid_argument& e) {
            cerr << "(Error) " << e.what() << "\n";
            continue;
        }
        if (args.empty()) continue;
        if (isSubscribe(args)) handleSubscription(args);
        else executeCommand(args);
    }
}

bool CLI::executeCommand(const vector<string>& args) {
    if (!redisClient.sendCommand(CommandHandler::buildRESPcommand(args)))
        throw runtime_error("Failed to send command.");

    auto reply = ResponseParser::readReply(redisClient.getsocketId());
    if (reply.type == '-') {
        cerr << reply.toString() << "\n";
        return false;
    }
    cout << reply.toString() << "\n";
    return true;
}

// Keep accepting messages while waiting for the user to exit Pub/Sub.
bool CLI::handleSubscription(const vector<string>& args) {
    if (!redisClient.sendCommand(CommandHandler::buildRESPcommand(args)))
        throw runtime_error("Failed to send SUBSCRIBE command.");

    int sockfd = redisClient.getsocketId();
    pollfd fds[2] = {{STDIN_FILENO, POLLIN, 0}, {sockfd, POLLIN, 0}};
    bool unsubscribing = false;
    bool subscribed = false;
    fds[0].fd = -1; // Check the first acknowledgement before accepting input.
    while (true) {
        if (!unsubscribing) startReadline("");
        waitForInput(fds);
        if (fds[1].revents & POLLIN) {
            auto message = ResponseParser::readReply(sockfd);
            if (message.type == '-') {
                if (unsubscribing) throw runtime_error(message.value);
                stopReadline();
                cerr << message.toString() << "\n";
                return false;
            }
            const auto& items = message.elements;
            if (items.size() != 3) throw runtime_error("Invalid Pub/Sub response.");
            if (items[0].value == "subscribe" && !subscribed) {
                subscribed = true;
                fds[0].fd = STDIN_FILENO;
                cout << "(Subscribed) Type 'exit'/'quit' to quit subscription mode.\n";
            }
            if (unsubscribing && items[0].value == "unsubscribe") {
                if (items[2].type == ':' && items[2].value == "0") break;
                continue;
            }
            cout << message.toString() << endl;
        }

        if (unsubscribing) continue;
        if (fds[0].revents & (POLLIN | POLLHUP)) rl_callback_read_char();
        if (readlineActive) continue;
        string input = trim(latestInput);
        if (input == "exit" || input == "quit") {
            if (!redisClient.sendCommand(CommandHandler::buildRESPcommand({"UNSUBSCRIBE"})))
                throw runtime_error("Failed to send UNSUBSCRIBE command.");
            unsubscribing = true;
            fds[0].fd = -1; // Wait for the final acknowledgement before reading the next command.
        } else {
            cout << "(Info) Type 'exit'/'quit' to leave subscription mode.\n";
        }
    }
    stopReadline();
    cout << "(Exited subscription mode)\n";
    return true;
}
