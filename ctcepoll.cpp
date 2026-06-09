#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/fcntl.h>
#include<sys/epoll.h>
#include <sys/types.h>
#include <arpa/inet.h>

// 初始化服务端的监听端口
int initserver(int port);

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

    // 读事件:
    // 1) 已连接队列中有已经准备好的socket（有新的客户端连上来了）
    // 2) 接收缓存中有数据可以读（对端发送的报文已到达）
    // 3) tcp连接已断开（对端调用close()函数关闭了连接）
    // 写事件: 发送缓冲区没有满，可以写入数据（可以向对端发送报文）

    //创建epoll句柄
    int epfd = epoll_create(1);
    if (epfd < 0) {
        perror("epoll_create() failed");
        close(listensock);
        return -1;
    }
    
    //为服务端的socket准备读事件
    epoll_event ev; // 用于保存epoll_event结构体的变量
    ev.events = EPOLLIN | EPOLLRDHUP; // 表示监听可读事件和对端关闭事件
    ev.data.fd = listensock; // 设置事件关联的文件描述符
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, listensock, &ev) < 0) { // 把需要监视的socket和事件加入epoll中
        perror("epoll_ctl() failed");
        close(listensock);
        close(epfd);
        return -1;
    }
    epoll_event events[1024];// 存放epoll返回的事件

    while (true)
    {
        //等待监视的socket发生事件
        int infds = epoll_wait(epfd, events, 1024, -1);
        // 返回失败
        if (infds < 0)
        {
            perror("epoll() failed"); 
            break;
        }

        // 如果infds == 0，表示超时，继续下一次循环
        if (infds == 0)
        {
            printf("epoll() timeout.\n"); 
            continue;
        }

        // 如果infds > 0，表示有事件发生，infds存放了已发生事件的个数
        for (int ii = 0; ii < infds; ii++)  // 修复：改为 < 而不是 <=
        {
            // 如果发生事件的是listensock，表示有新的客户端连上来了
            if (events[ii].data.fd == listensock)
            {
                struct sockaddr_in client;
                socklen_t len = sizeof(client);
                int clientsock = accept(listensock, (struct sockaddr *)&client, &len);
                if (clientsock < 0) { 
                    perror("accept() failed"); 
                    continue; 
                }

                printf("accept client(socket=%d) ok.\n", clientsock);

                ev.data.fd = clientsock; // 设置事件关联的文件描述符
                ev.events = EPOLLIN | EPOLLRDHUP; // 监听可读事件和对端关闭事件
                if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientsock, &ev) < 0) { // 把需要监视的socket和事件加入epoll中
                    perror("epoll_ctl() failed");
                    close(clientsock); // 修复：添加失败时关闭客户端套接字
                    continue;
                }
            }
            else
            {
                // 客户端连接的socket有事件，表示有数据可读，或客户端已断开连接
                char buffer[1024];
                memset(buffer, 0, sizeof(buffer));

                if (recv(events[ii].data.fd, buffer, sizeof(buffer), 0) <= 0 || (events[ii].events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)))
                {
                    // 如果客户端的连接已断开
                    printf("client(eventfd=%d) disconnected.\n", events[ii].data.fd);
                    epoll_ctl(epfd, EPOLL_CTL_DEL, events[ii].data.fd, NULL); // 从epoll中删除该文件描述符
                    close(events[ii].data.fd);                   // 关闭客户端的socket
                }
                else
                {
                    // 如果客户端有报文发过来
                    printf("recv(eventfd=%d):%s\n", events[ii].data.fd, buffer);
                    // 把接收到的报文内容原封不动的发回去
                    send(events[ii].data.fd, buffer, strlen(buffer), 0);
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
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket() failed"); 
        return -1;
    }

    int opt = 1; 
    unsigned int len = sizeof(opt);
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, len);

    struct sockaddr_in servaddr;
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(port);

    if (bind(sock, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
    {
        perror("bind() failed"); 
        close(sock); 
        return -1;
    }

    if (listen(sock, 5) != 0)
    {
        perror("listen() failed"); 
        close(sock); 
        return -1;
    }

    return sock;
}
/*
1.服务端初始化：创建监听 socket → 创建 epoll → 注册监听 fd 到 epoll → 进入 epoll_wait 循环等待；
2.客户端连接：客户端 connect 发起握手 → 内核完成三次握手 → listensock 触发 EPOLLIN；
3.获取客户端 fd：accept 取出新连接，生成 clientsock → 将 clientsock 注册进 epoll；
4.双向对话：客户端 send 发数据 → clientsock 触发 EPOLLIN → 服务端 read 读取 → send 回复；
5.断开清理：客户端 close → clientsock 触发关闭事件 → epoll 删除 fd + close 释放资源；
6.循环回到epoll_wait，持续处理新连接和现有客户端消息。
*/