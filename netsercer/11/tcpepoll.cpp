#include "TcpServer.h"

// 多Reactor TCP Echo Server
// 用法: ./tcpepoll <ip> <port> [worker_count]
//   ip/port: 监听地址
//   worker_count: worker线程数（可选，默认3）
//
// 架构: 1 boss线程(accept) + N worker线程(客户端I/O)
//   每个worker有独立的EventLoop + Epoll实例
int main(int argc, char *argv[])
{
    if (argc < 3) {
        printf("usage: ./tcpepoll ip port [worker_count]\n");
        printf("  worker_count: worker线程数(默认3)\n");
        return -1;
    }

    // 可选的第3个参数：worker线程数
    int workerCount = (argc >= 4) ? atoi(argv[3]) : 3;

    TcpServer server(argv[1], atoi(argv[2]), workerCount);
    server.start();  // 启动worker线程 + boss事件循环（阻塞主线程）

    return 0;
}
