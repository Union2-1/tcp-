/*
 * 程序名：client.cpp，此程序用于演示socket的客户端，支持从终端输入消息发送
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

int main(int argc, char *argv[])
{
    if (argc!=3)
    {
        cout << "使用方法:./client 服务端的IP 服务端的端口\n示例:./client 192.168.101.139 5005\n\n";
        return -1;
    }

    // 第1步：创建客户端的socket。
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1)
    {
        perror("socket"); return -1;
    }

    // 第2步：向服务器发起连接请求。
    struct hostent* h;   // 用于存放服务端IP的数据结构。
    if ( (h = gethostbyname(argv[1])) == 0 )   // 指定服务端的ip地址。
    {
        cout << "gethostbyname failed.\n" << endl; close(sockfd); return -1;
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(atoi(argv[2]));
    memcpy(&servaddr.sin_addr, h->h_addr, h->h_length);

    if (connect(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) == -1)
    {
        perror("connect"); close(sockfd); return -1;
    }

    cout << "成功连接到服务器 " << argv[1] << ":" << argv[2] << endl;
    cout << "输入 'quit' 或 'exit' 退出程序\n\n";

    // 第3步：与服务端通信，从终端读取用户输入并发送
    char buffer[1024];
    while(true)
    {
        // 显示提示符并读取用户输入
        cout << "> ";
        fflush(stdout);
        
        // 读取用户输入
        if(fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            break; // 用户按下Ctrl+D或输入流结束
        }
        
        // 移除换行符
        size_t len = strlen(buffer);
        if(len > 0 && buffer[len-1] == '\n') {
            buffer[len-1] = '\0';
        }
        
        // 检查是否为退出命令
        if(strcmp(buffer, "quit") == 0 || strcmp(buffer, "exit") == 0) {
            cout << "正在断开连接...\n";
            break;
        }
        
        // 如果输入为空，则继续循环
        if(strlen(buffer) == 0) {
            continue;
        }
        
        // 向服务端发送用户输入的消息
        int iret;
        if ((iret = send(sockfd, buffer, strlen(buffer), 0)) <= 0)
        {
            perror("send"); break;
        }
        cout << "已发送: " << buffer << endl;

        // 接收服务端的回应
        memset(buffer, 0, sizeof(buffer));
        if ((iret = recv(sockfd, buffer, sizeof(buffer), 0)) <= 0)
        {
            cout << "接收失败，错误码=" << iret << endl; 
            break;
        }
        cout << "收到: " << buffer << endl;
    }

    // 第4步：关闭socket，释放资源。
    close(sockfd);
    cout << "客户端已退出\n";
}