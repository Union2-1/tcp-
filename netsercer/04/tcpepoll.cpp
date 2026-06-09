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
// 初始化服务端的监听端口

// 设置文件描述符为非阻塞


int main(int argc, char *argv[])
{
    if (argc != 3) { 
        printf("usage: ./ctcepoll port\n"); 
        return -1; 
    }
/*
    // 初始化服务端用于监听的socket
    int listensock  = socket(AF_INET, SOCK_STREAM|SOCK_NONBLOCK, 0);
    if (listensock < 0) { perror("socket() failed"); return -1; }
    //设置sock的属性
    int opt = 1;
    setsockopt(listensock, SOL_SOCKET, SO_REUSEADDR, &opt, static_cast<socklen_t>(sizeof(opt)));//允许端口重用
    setsockopt(listensock, SOL_SOCKET, TCP_NODELAY, &opt, static_cast<socklen_t>(sizeof(opt)));//禁用Nagle算法
    setsockopt(listensock, SOL_SOCKET, SO_REUSEPORT, &opt, static_cast<socklen_t>(sizeof(opt)));//允许端口重用
    //struct sockaddr_in servaddr;
    //servaddr.sin_family = AF_INET;
    //servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    //servaddr.sin_port = htons(port);
    InetAddress servaddr(argv[1], atoi(argv[2]));

    if (bind(listensock,servaddr.addr(), sizeof(sockaddr)) < 0)
    { perror("bind() failed"); close(listensock); return -1; }

    if (listen(listensock, 128) != 0)
    { perror("listen() failed"); close(listensock); return -1; }


*/
    Socket servsock(createnonblocking());
    InetAddress servaddr(argv[1], atoi(argv[2]));
    servsock.setkeepalive(true);
    servsock.setreuseaddr(true);
    servsock.settcpnodelay(true);
    servsock.setreuseport(true);
    servsock.bind(servaddr);
    servsock.listen();
    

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

    while (true)
    {
        int infds = epoll_wait(epfd, events, 1024, -1);
        if (infds < 0) { perror("epoll_wait() failed"); break; }
        if (infds == 0) continue;

        for (int ii = 0; ii < infds; ii++)
        {
            int fd = events[ii].data.fd;

            if (fd == servsock.fd())
            {
                //struct sockaddr_in peeraddr;
                //socklen_t len = sizeof(peeraddr);

                // 非阻塞accept
                //int clientsock = accept4(servsock.fd(), (struct sockaddr *)&peeraddr, &len,SOCK_NONBLOCK);
                InetAddress clientaddr;
                Socket*clientsock = new Socket(servsock.accept(&clientaddr));
                if (clientsock->fd() < 0) { 
                    // 如果是暂时没有连接，忽略
                    if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
                    perror("accept() failed"); 
                    continue; 
                }

                printf("accept client(fd=%d,ip=%s,port=%d) ok.\n",clientsock->fd(),clientaddr.ip(),clientaddr.port());

                // 客户端socket设置非阻塞

                ev.data.fd = clientsock->fd();
                ev.events = EPOLLIN | EPOLLRDHUP | EPOLLET;  // 客户端也使用边缘触发
                if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientsock->fd(), &ev) < 0) {
                    perror("epoll_ctl() failed");
                    close(clientsock->fd());
                    continue;
                }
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
                if (n == 0 || (events[ii].events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)))
                {
                    printf("client(eventfd=%d) disconnected.\n", fd);
                    epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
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
                        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                    }
                }
            }
        }
    }

    close(epfd);
    close(servsock.fd());
    return 0;
}
