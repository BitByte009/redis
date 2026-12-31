#include <charconv>
#include <iostream>
#include <string>
#include "CLI.h"

using namespace std;

int main(int argc, char* argv[]) {
    string host = "127.0.0.1";
    int port = 6379;
    int i = 1;

    // Options come before the Redis command. Keep the rest of argv unchanged.
    while (i < argc) {
        string arg = argv[i];
        if (arg == "--help") {
            cout << "Usage: my_redis_cli [-h host] [-p port] [command arguments...]\n";
            return 0;
        }
        if (arg != "-h" && arg != "-p") break;
        if (++i >= argc) {
            cerr << "Missing value for " << arg << "\n";
            return 1;
        }
        string value = argv[i++];
        if (arg == "-h") {
            host = value;
        } else {
            auto end = value.data() + value.size();
            auto result = from_chars(value.data(), end, port);
            if (result.ec != errc() || result.ptr != end || port < 1 || port > 65535) {
                cerr << "Invalid port\n";
                return 1;
            }
        }
    }
    vector<string> commandArgs(argv + i, argv + argc);
    CLI cli(host, port);
    return cli.run(commandArgs) ? 0 : 1;
}
