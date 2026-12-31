#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <vector>
#include <string>
using namespace std;

class CommandHandler{
    public:
    //split command into tokens
    static vector<string> splitArgs(const string &input);
    //build resp command from the vector arguements
    static string buildRESPcommand(const vector<string> &args);

};


#endif