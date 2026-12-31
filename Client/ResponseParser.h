#ifndef RESPONSEPARSER_H
#define RESPONSEPARSER_H

#include <string>
#include <vector>

// Keep arrays and errors typed until the CLI decides how to display them.
struct RedisReply {
    char type;
    std::string value;
    std::vector<RedisReply> elements;

    std::string toString() const;
};

class ResponseParser {
public:
    static RedisReply readReply(int sockId);
    static std::string parseResponse(int sockId);

private:
    static RedisReply parse(int sockId, int depth, size_t &remaining);
};

#endif
