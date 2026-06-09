/*
 * 程序名：ctcpclient.cpp，此程序用于演示socket的客户端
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

class ctcpclient{
public:
    int m_clientfd; //客户端的socket,
    string m_ip;
    unsigned short m_port;
    
    ctcpclient();  // 构造函数
    ~ctcpclient(); // 析构函数
    
    bool connectToServer(const string &ip, unsigned short port);  // 连接服务器
    bool sendData(const char* data, int len);                     // 发送数据
    int recvData(char* buffer, int bufferSize);                   // 接收数据
    void closeConnection();                                       // 关闭连接
};

// 构造函数
ctcpclient::ctcpclient()
{
    m_clientfd = -1;
    m_ip = "";
    m_port = 0;
}

// 析构函数
ctcpclient::~ctcpclient()
{
    closeConnection();
}

// 连接服务器
bool ctcpclient::connectToServer(const string &ip, unsigned short port)
{
    m_ip = ip;
    m_port = port;

    // 创建客户端的socket
    m_clientfd = socket(AF_INET, SOCK_STREAM, 0);
    if (m_clientfd == -1)
    {
        perror("socket");
        return false;
    }

    struct hostent* h;   // 用于存放服务端IP的数据结构
    if ((h = gethostbyname(m_ip.c_str())) == 0)   // 指定服务端的ip地址
    {
        cout << "gethostbyname failed.\n" << endl;
        close(m_clientfd);
        return false;
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(m_port);
    memcpy(&servaddr.sin_addr, h->h_addr, h->h_length);

    if (connect(m_clientfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) == -1)
    {
        perror("connect");
        close(m_clientfd);
        return false;
    }
    
    return true;
}

// 发送数据
bool ctcpclient::sendData(const char* data, int len)
{
    int iret = send(m_clientfd, data, len, 0);
    return (iret > 0);
}

// 接收数据
int ctcpclient::recvData(char* buffer, int bufferSize)
{
    int iret = recv(m_clientfd, buffer, bufferSize, 0);
    return iret;
}

// 关闭连接
void ctcpclient::closeConnection()
{
    if (m_clientfd != -1)
    {
        close(m_clientfd);
        m_clientfd = -1;
    }
}

int main(int argc, char *argv[])
{
    if (argc!=3)
    {
        cout << "Using:./demo3 服务端的IP 服务端的端口\nExample:./demo3 172.24.53.194 5005\n\n";
        return -1;
    }

    ctcpclient client;
    
    if (!client.connectToServer(argv[1], atoi(argv[2])))
    {
        return -1;
    }

    // 与服务端通信，发送一个请求报文后等待回复，然后再发下一个请求报文
    char buffer[1024];
    for (int ii=0; ii<12; ii++)  // 循环12次，将与服务端进行12次通讯
    {
        memset(buffer, 0, sizeof(buffer));
        sprintf(buffer, "这是第%d个超级女生，编号%03d。", ii+1, ii+1);  // 生成请求报文内容
        
        // 向服务端发送请求报文
        if (!client.sendData(buffer, strlen(buffer)))
        {
            perror("send");
            break;
        }
        cout << "发送：" << buffer << endl;

        memset(buffer, 0, sizeof(buffer));
        // 接收服务端的回应报文，如果服务端没有发送回应报文，recv()函数将阻塞等待
        int iret = client.recvData(buffer, sizeof(buffer));
        if (iret <= 0)
        {
            cout << "iret=" << iret << endl;
            break;
        }
        cout << "接收：" << buffer << endl;

        sleep(1);
    }

    // 关闭连接
    client.closeConnection();
}