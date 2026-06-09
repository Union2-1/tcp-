#pragma once

#include "EventLoop.h"
#include "Socket.h"
#include "InetAddress.h"
#include "Channel.h"
#include <string>

class TcpServer
{
public:
    TcpServer(const std::string &ip, uint16_t port);
    ~TcpServer();

    void start();   // 开始监听并进入事件循环

private:
    EventLoop loop_;              // 事件循环
    Socket servsock_;             // 服务端socket
    InetAddress servaddr_;        // 服务端地址
    Channel servchannel_;         // 服务端channel
};
