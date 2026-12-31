#include "CommandHandler.h"
#include <cctype>
#include <sstream>
#include <stdexcept>
using namespace std;

vector<string> CommandHandler::splitArgs(const string& input) {
    vector<string> tokens;
    string token;
    char quote = 0;
    bool started = false;
    for (size_t i = 0; i < input.size(); i++) {
        char c = input[i];
        if (!quote && isspace(static_cast<unsigned char>(c))) {
            if (started) tokens.push_back(token);
            token.clear();
            started = false;
            continue;
        }
        started = true; // Keep empty quoted arguments.
        if (!quote && (c == '"' || c == '\'')) quote = c;
        else if (quote && c == quote) quote = 0;
        else if (c == '\\' && quote && i + 1 < input.size() &&
                 (input[i+1] == quote || input[i+1] == '\\')) token += input[++i];
        else token += c;
    }
    if (quote) throw invalid_argument("Unclosed quote.");
    if (started) tokens.push_back(token);
    return tokens;
}

// A RESP2 command is an array of length-prefixed bulk strings.
string CommandHandler::buildRESPcommand(const vector<string>& args) {
    ostringstream oss;
    oss << "*" << args.size() << "\r\n";
    for (const auto& arg : args)
        oss << "$" << arg.size() << "\r\n" << arg << "\r\n";
    return oss.str();
}
