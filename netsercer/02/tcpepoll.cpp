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
// 初始化服务端的监听端口
int initserver(int port);

// 设置文件描述符为非阻塞


int main(int argc, char *argv[])
{
    if (argc != 2) { 
        printf("usage: ./ctcepoll port\n"); 
        return -1; 
    }

    // 初始化服务端用于监听的socket
    int listensock = initserver(atoi(argv[1]));
    printf("listensock=%d\n", listensock);

    if (listensock < 0) { 
        printf("initserver() failed.\n"); 
        return -1; 
    }


    //创建epoll句柄
    int epfd = epoll_create(1);
    if (epfd < 0) {
        perror("epoll_create() failed");
        close(listensock);
        return -1;
    }
    
    //为服务端的socket准备读事件
    epoll_event ev;
    ev.events = EPOLLIN | EPOLLRDHUP | EPOLLET;  // 添加 EPOLLET 边缘触发
    ev.data.fd = listensock;
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, listensock, &ev) < 0) {
        perror("epoll_ctl() failed");
        close(listensock);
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

            if (fd == listensock)
            {
                struct sockaddr_in client;
                socklen_t len = sizeof(client);

                // 非阻塞accept
                int clientsock = accept4(listensock, (struct sockaddr *)&client, &len,SOCK_NONBLOCK);
                if (clientsock < 0) { 
                    // 如果是暂时没有连接，忽略
                    if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
                    perror("accept() failed"); 
                    continue; 
                }

                printf("accept client(socket=%d) ok.\n", clientsock);

                // 客户端socket设置非阻塞

                ev.data.fd = clientsock;
                ev.events = EPOLLIN | EPOLLRDHUP | EPOLLET;  // 客户端也使用边缘触发
                if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientsock, &ev) < 0) {
                    perror("epoll_ctl() failed");
                    close(clientsock);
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
    close(listensock);
    return 0;
}

// 初始化服务端的监听端口
int initserver(int port)
{
    int sock = socket(AF_INET, SOCK_STREAM|SOCK_NONBLOCK, 0);
    if (sock < 0) { perror("socket() failed"); return -1; }
    //设置sock的属性
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, static_cast<socklen_t>(sizeof(opt)));//允许端口重用
    setsockopt(sock, SOL_SOCKET, TCP_NODELAY, &opt, static_cast<socklen_t>(sizeof(opt)));//禁用Nagle算法
    setsockopt(sock, SOL_SOCKET, SO_REUSEPORT, &opt, static_cast<socklen_t>(sizeof(opt)));//允许端口重用
    struct sockaddr_in servaddr;
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(port);

    if (bind(sock, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
    { perror("bind() failed"); close(sock); return -1; }

    if (listen(sock, 128) != 0)
    { perror("listen() failed"); close(sock); return -1; }

    return sock;
}