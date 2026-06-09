#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <errno.h>
#include <netinet/tcp.h>
#include "InetAddress.h"
#include "Socket.h"
#include "Epoll.h"
#include "EventLoop.h"
// 初始化服务端的监听端口

// 设置文件描述符为非阻塞


int main(int argc, char *argv[])
{
    if (argc != 3) { 
        printf("usage: ./ctcepoll port\n"); 
        return -1; 
    }

    Socket servsock(createnonblocking());
    InetAddress servaddr(argv[1], atoi(argv[2]));
    servsock.setkeepalive(true);
    servsock.setreuseaddr(true);
    servsock.settcpnodelay(true);
    servsock.setreuseport(true);
    servsock.bind(servaddr);
    servsock.listen();

    EventLoop loop;
    //Epoll ep;
    Channel *servchannel=new Channel(servsock.fd(),loop.ep());
    servchannel->setreadcallback(std::bind(&Channel::newcconnection,servchannel,&servsock));  
    servchannel->enablereading();
    /*while(true)      // 事件循环。
    {
        //std::vector<epoll_event> evs;    //存放epoll_wait()返回事件。
        std::vector<Channel *> channels=ep.loop();    //等待监视的fd有事件发生。

        for(auto &ch:channels)
        {   
            ch->handleevent();
        }
    }
    */
    // Epoll析构函数会自动关闭epollfd_
}