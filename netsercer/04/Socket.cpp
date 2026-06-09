/*
#pragma once
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<string.h>
#include<unistd.h>
#include<errno.h>
#include"InetAddress.h"

// 封装socket
class Socket {
public:
    Socket(int fd);// 构造函数
    ~Socket();// 析构函数
    int fd() const;// 返回socket文件描述符,fd_
    void setreuseaddr(bool on);// 设置地址复用,true时允许地址复用,false时不允许
    void setreuseport(bool on);// 设置端口复用
    void settcpnodelay(bool on);// 设置TCP_NODELAY
    void setkeepalive(bool on);// 设置keepalive
    void bind(const InetAddress &servaddr);// 绑定
    void listen(int nn=128);// 监听
    void accept(InetAddress *clientaddr);// 接受连接
private:
    const int fd_; // socket文件描述符,在构造函数中传入
};
*/
#include"Socket.h"
#include<netinet/tcp.h>

int createnonblocking()
{
    int listenfd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_TCP);
    if(listenfd < 0)
    {
        perror("socket error");
        exit(-1);
    }
    return listenfd;
}
Socket::Socket(int fd):fd_(fd){}

Socket::~Socket(){close(fd_);}
int Socket::fd()const{
    return fd_;
}
void Socket::setkeepalive(bool on){
    int optval=on?1:0;
    ::setsockopt(fd_,SOL_SOCKET,SO_KEEPALIVE,&optval,sizeof(optval));
}
void Socket::setreuseaddr(bool on){
    int optval=on?1:0;
    ::setsockopt(fd_,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval));
}
void Socket::setreuseport(bool on){
    int optval=on?1:0;
    ::setsockopt(fd_,SOL_SOCKET,SO_REUSEPORT,&optval,sizeof(optval));
}
void Socket::settcpnodelay(bool on){
    int optval=on?1:0;
    ::setsockopt(fd_,IPPROTO_TCP,TCP_NODELAY,&optval,sizeof(optval));
}
void Socket::bind(const InetAddress &servaddr){
    if (::bind(fd_,servaddr.addr(), sizeof(sockaddr)) < 0)
    { perror("bind() failed"); close(fd_);exit(-1); }
}
void Socket::listen(int nn){
    if (::listen(fd_,nn) != 0)
    { perror("listen() failed"); close(fd_);exit(-1); }
}
int Socket::accept(InetAddress *clientaddr){
    sockaddr_in peeraddr;
    socklen_t peerlen = sizeof(peeraddr);
    int clientfd = ::accept4(fd_,(sockaddr*)&peeraddr,&peerlen,SOCK_NONBLOCK);
    clientaddr->setaddr(peeraddr);
    return clientfd;
}