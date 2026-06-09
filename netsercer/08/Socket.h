#pragma once
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<string.h>
#include<unistd.h>
#include<errno.h>
#include"InetAddress.h"
int createnonblocking();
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
    int accept(InetAddress &clientaddr);// 接受连接
private:
    const int fd_; // socket文件描述符,在构造函数中传入
};