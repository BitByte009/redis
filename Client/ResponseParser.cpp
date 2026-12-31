#include "ResponseParser.h"
#include <cerrno>
#include <charconv>
#include <stdexcept>
#include <sys/socket.h>
using namespace std;

static void readBytes(int sockfd, char *buffer, size_t length) {
    while (length > 0) {
        ssize_t n = recv(sockfd, buffer, length, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) throw runtime_error("Connection closed or incomplete reply.");
        buffer += n;
        length -= n;
    }
}

static char readChar(int sockfd) {
    char c;
    readBytes(sockfd, &c, 1);
    return c;
}

static string readLine(int sockfd) {
    string line;
    while (true) {
        char c = readChar(sockfd);
        if (c == '\r' && readChar(sockfd) == '\n') return line;
        if (c == '\r' || c == '\n' || line.size() >= 65536)
            throw runtime_error("Invalid RESP header.");
        line += c;
    }
}

static long long readNumber(const string &line) {
    long long value;
    auto end = line.data() + line.size();
    auto result = from_chars(line.data(), end, value);
    if (result.ec != errc() || result.ptr != end)
        throw runtime_error("Invalid RESP number.");
    return value;
}

RedisReply ResponseParser::parse(int sockfd, int depth, size_t &remaining) {
    if (depth > 64) throw runtime_error("Array nesting too deep.");
    char type = readChar(sockfd);
    string line = readLine(sockfd);
    if (line.size() + 3 > remaining) throw runtime_error("Reply too large.");
    remaining -= line.size() + 3;

    if (type == '+' || type == '-' || type == ':') {
        if (type == ':') readNumber(line);
        return {type, line, {}};
    }
    if (type != '$' && type != '*') throw runtime_error("Unknown RESP2 reply type.");

    long long length = readNumber(line);
    if (length == -1) return {type, "(nil)", {}};
    if (length < 0 || static_cast<size_t>(length) > remaining)
        throw runtime_error("Invalid RESP length.");

    RedisReply reply{type, "", {}};
    if (type == '$') {
        remaining -= length;
        reply.value.resize(length);
        readBytes(sockfd, reply.value.data(), length);
        if (readChar(sockfd) != '\r' || readChar(sockfd) != '\n')
            throw runtime_error("Invalid bulk string ending.");
    } else {
        if (length > 1000000) throw runtime_error("Too many array elements.");
        for (long long i = 0; i < length; i++)
            reply.elements.push_back(parse(sockfd, depth + 1, remaining));
    }
    return reply;
}

RedisReply ResponseParser::readReply(int sockfd) {
    size_t remaining = 64 * 1024 * 1024;
    return parse(sockfd, 0, remaining);
}

string RedisReply::toString() const {
    if (type == '-') return "(Error) " + value;
    if (type != '*' || elements.empty()) return value;

    string result;
    for (size_t i = 0; i < elements.size(); i++) {
        if (i) result += '\n';
        result += elements[i].toString();
    }
    return result;
}

string ResponseParser::parseResponse(int sockfd) {
    return readReply(sockfd).toString();
}
