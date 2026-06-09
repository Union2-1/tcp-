#include "TcpServer.h"
#include <functional>

TcpServer::TcpServer(const std::string &ip, uint16_t port)
    : servsock_(createnonblocking())
    , servaddr_(ip, port)
    , servchannel_(servsock_.fd(), loop_.ep())
{
    servsock_.setkeepalive(true);
    servsock_.setreuseaddr(true);
    servsock_.settcpnodelay(true);
    servsock_.setreuseport(true);
    servsock_.bind(servaddr_);
    servsock_.listen();

    servchannel_.setreadcallback(
        std::bind(&Channel::newcconnection, &servchannel_, &servsock_));
}

TcpServer::~TcpServer()
{
}

void TcpServer::start()
{
    servchannel_.enablereading();
    loop_.run();
}
