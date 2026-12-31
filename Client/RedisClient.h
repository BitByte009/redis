#ifndef redis_client_header
#define redis_client_header
#include <string>
#include <iostream>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>


using namespace std;

class RedisClient{
    public:
    RedisClient(const string &host,int port);
    RedisClient(const RedisClient&) = delete;
    RedisClient& operator=(const RedisClient&) = delete;
    
    ~RedisClient();

    bool connectToServer();
    void disconnect();
    int getsocketId() const;
    bool sendCommand(const string &command);
    private:
    int socketId;
    string host;
    int port;

};


#endif 
