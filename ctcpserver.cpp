/*
 * 程序名：demo2.cpp，此程序用于演示socket通信的服务端
 */
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
using namespace std;

class ctcpserver {
private:
    int m_listenfd;  // 监听socket
    int m_clientfd;  // 客户端连接socket
    unsigned short m_port;  // 服务端口

public:
    ctcpserver();                    // 构造函数
    ~ctcpserver();                   // 析构函数
    bool createSocket();             // 创建socket
    bool bindPort(unsigned short port);  // 绑定端口
    bool listenClient();             // 开始监听
    bool acceptClient();             // 接受客户端连接
    bool communicate();              // 与客户端通信
    void closeClient();              // 关闭客户端连接
    void closeServer();              // 关闭服务器
    int getListenfd() const { return m_listenfd; }   // 获取监听socket
    int getClientfd() const { return m_clientfd; }   // 获取客户端socket
};

// 构造函数
ctcpserver::ctcpserver()
{
    m_listenfd = -1;
    m_clientfd = -1;
    m_port = 0;
}

// 析构函数
ctcpserver::~ctcpserver()
{
    closeClient();
    closeServer();
}

// 创建socket
bool ctcpserver::createSocket()
{
    m_listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (m_listenfd == -1)
    {
        perror("socket");
        return false;
    }
    return true;
}

// 绑定端口
bool ctcpserver::bindPort(unsigned short port)
{
    m_port = port;

    struct sockaddr_in servaddr;      // 用于存放服务端IP和端口的数据结构
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;      // 指定协议
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY); // 服务端任意网卡的IP都可以用于通讯
    servaddr.sin_port = htons(m_port);     // 指定通信端口，普通用户只能用1024以上的端口
    
    // 绑定服务端的IP和端口
    if (bind(m_listenfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) != 0)
    {
        perror("bind");
        close(m_listenfd);
        return false;
    }
    return true;
}

// 开始监听
bool ctcpserver::listenClient()
{
    if (listen(m_listenfd, 5) != 0)
    {
        perror("listen");
        close(m_listenfd);
        return false;
    }
    return true;
}

// 接受客户端连接
bool ctcpserver::acceptClient()
{
    m_clientfd = accept(m_listenfd, 0, 0);
    if (m_clientfd == -1)
    {
        perror("accept");
        close(m_listenfd);
        return false;
    }
    cout << "客户端已连接。\n";
    return true;
}

// 与客户端通信
bool ctcpserver::communicate()
{
    char buffer[1024];
    while (true)
    {
        int iret;
        memset(buffer, 0, sizeof(buffer));
        // 接收客户端的请求报文，如果客户端没有发送请求报文，recv()函数将阻塞等待
        // 如果客户端已断开连接，recv()函数将返回0
        if ((iret = recv(m_clientfd, buffer, sizeof(buffer), 0)) <= 0)
        {
            cout << "iret=" << iret << endl;
            break;
        }
        cout << "接收：" << buffer << endl;

        strcpy(buffer, "ok"); // 生成回应报文内容
        // 向客户端发送回应报文
        if ((iret = send(m_clientfd, buffer, strlen(buffer), 0)) <= 0)
        {
            perror("send");
            break;
        }
        cout << "发送：" << buffer << endl;
    }
    return true;
}

// 关闭客户端连接
void ctcpserver::closeClient()
{
    if (m_clientfd != -1)
    {
        close(m_clientfd);
        m_clientfd = -1;
    }
}

// 关闭服务器
void ctcpserver::closeServer()
{
    if (m_listenfd != -1)
    {
        close(m_listenfd);
        m_listenfd = -1;
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        cout << "Using:./demo4 通讯端口\nExample:./demo4 5005\n\n";
        cout << "注意：运行服务端程序的Linux系统的防火墙必须要开通5005端口。\n";
        cout << "      如果是云服务器，还要开通云平台的访问策略。\n\n";
        return -1;
    }

    ctcpserver server;

    // 第1步：创建服务端的socket
    if (!server.createSocket())
    {
        return -1;
    }

    // 第2步：把服务端用于通信的IP和端口绑定到socket上
    if (!server.bindPort(atoi(argv[1])))
    {
        return -1;
    }

    // 第3步：把socket设置为可连接（监听）的状态
    if (!server.listenClient())
    {
        return -1;
    }

    // 第4步：受理客户端的连接请求，如果没有客户端连上来，accept()函数将阻塞等待
    if (!server.acceptClient())
    {
        return -1;
    }

    // 第5步：与客户端通信，接收客户端发过来的报文后，回复ok
    server.communicate();

    // 第6步：关闭socket，释放资源
    server.closeServer();
    server.closeClient();
}