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
    
/*
    //创建epoll句柄
    int epfd = epoll_create(1);
    if (epfd < 0) {
        perror("epoll_create() failed");
        close(servsock.fd());
        return -1;
    }
    
    //为服务端的socket准备读事件
    epoll_event ev;
    ev.events = EPOLLIN | EPOLLRDHUP | EPOLLET;  // 添加 EPOLLET 边缘触发
    ev.data.fd = servsock.fd();
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, servsock.fd(), &ev) < 0) {
        perror("epoll_ctl() failed");
        close(servsock.fd());
        close(epfd);
        return -1;
    }

    epoll_event events[1024];
*/
    Epoll epfd;
    epfd.addfd(servsock.fd(), EPOLLIN | EPOLLRDHUP | EPOLLET);
    std::vector<epoll_event> evs;

    while (true)
    {
        /*
        int infds = epoll_wait(epfd, events, 1024, -1);
        if (infds < 0) { perror("epoll_wait() failed"); break; }
        if (infds == 0) continue;
        */
        evs=epfd.loop();
        //for (int ii = 0; ii < infds; ii++)
        for(auto &ev:evs)
        {
            int fd = ev.data.fd;

            if (fd == servsock.fd())
            {
                InetAddress clientaddr;
                Socket*clientsock = new Socket(servsock.accept(&clientaddr));
                if (clientsock->fd() < 0) { 
                    // 如果是暂时没有连接，忽略
                    if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
                    perror("accept() failed"); 
                    continue; 
                }

                printf("accept client(fd=%d,ip=%s,port=%d) ok.\n",clientsock->fd(),clientaddr.ip(),clientaddr.port());

                // 使用封装的Epoll类添加客户端socket
                epfd.addfd(clientsock->fd(), EPOLLIN | EPOLLRDHUP | EPOLLET);
            }
            else
            {
                char buffer[1024];
                int n;

                // 边缘触发：必须循环读取直到 EAGAIN
                while ((n = recv(fd, buffer, sizeof(buffer)-1, 0)) > 0)
                {
                    buffer[n] = '\0';
                    printf("recv(eventfd=%d):%s\n", fd, buffer);
                    send(fd, buffer, n, 0);
                }

                // 处理 recv <= 0 的情况
                if (n == 0 || (ev.events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)))
                {
                    printf("client(eventfd=%d) disconnected.\n", fd);
                    // 使用封装的Epoll类删除文件描述符
                    epfd.delfd(fd);
                    close(fd);
                }
                else if (n == -1)
                {
                    if (errno == EAGAIN || errno == EWOULDBLOCK)
                    {
                        // 数据已读完，正常退出循环
                        continue;
                    }
                    else
                    {
                        // 其他错误
                        perror("recv() error");
                        printf("client(eventfd=%d) error, closing.\n", fd);
                        // 使用封装的Epoll类删除文件描述符
                        epfd.delfd(fd);
                        close(fd);
                    }
                }
            }
        }
    }

    // Epoll析构函数会自动关闭epollfd_
    close(servsock.fd());
    return 0;
}