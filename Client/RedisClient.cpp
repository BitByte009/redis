/*
Establishing a TCP Connection to Redis (RedisClient)
    Uses Berkeley sockets to open a TCP connection to the Redis server.
    Supports IPv4 and IPv6 resolution using getaddrinfo.
    
    Implements:
        connectToServer() → Establishes the connection.
        sendCommand() → Sends a command over the socket.
        disconnect() → Closes the socket when finished.
*/
#include "RedisClient.h"
#include <cerrno>
using namespace std;
RedisClient::RedisClient(const string& host,int port)
    : socketId(-1),host(host),port(port){}

RedisClient::~RedisClient(){
    disconnect();
}

bool RedisClient::connectToServer()
{
    if (socketId != -1) return true;
    struct addrinfo hints,*res=nullptr;
    memset(&hints,0,sizeof(hints));
    hints.ai_family=AF_UNSPEC;//ipv4 or ipv6
    //sock_stream TCP sock_dgram UDP
    hints.ai_socktype=SOCK_STREAM;
    
    
    string portStr=to_string(port);
    int err=getaddrinfo(host.c_str(),portStr.c_str(),&hints,&res);
    if(err!=0)
    {
        cerr<<"getaddrinfo:"<<gai_strerror(err)<<"\n";
        return false;
    }
    for(auto p=res;p!=nullptr ; p=p->ai_next)
    {
        socketId=socket(p->ai_family,p->ai_socktype,p->ai_protocol);
        if(socketId==-1)
        continue;
        if(connect(socketId,p->ai_addr,p->ai_addrlen)==0)
        break;
        close(socketId);
        socketId=-1;
    }
    freeaddrinfo(res);
    if(socketId==-1)
    {
        cerr<<"could not connect to "<<host<<" : "<<port<<endl;
        return false;

    }
    return true;
}

void RedisClient::disconnect()
{
    if(socketId!=-1)
    {
        close(socketId);
        socketId=-1;
        
    }
}

int RedisClient::getsocketId() const
{
    return socketId;
}
bool RedisClient::sendCommand(const std::string &command) {
    if (socketId == -1) return false;

    // A single send may only write part of the command.
    size_t sent = 0;
    while (sent < command.size()) {
        ssize_t n = send(socketId, command.data() + sent, command.size() - sent, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            disconnect();
            return false;
        }
        sent += n;
    }
    return true;
}
