#ifndef CLI_H
#define CLI_H

#include <string>
#include <vector>
#include "RedisClient.h"
#include "CommandHandler.h"
#include "ResponseParser.h"

class CLI {
public:
    CLI(const std::string& host, int port);
    bool run(const std::vector<std::string>& commandArgs);
    bool executeCommand(const std::vector<std::string>& commandArgs);
    bool handleSubscription(const std::vector<std::string>& commandArgs);

private:
    void interactiveMode();
    std::string host;
    int port;
    RedisClient redisClient;
};

#endif
