#pragma once
#include "EventLoop.h"
#include "Socket.h"
#include "InetAddress.h"
#include "Channel.h"
#include <string>
#include <vector>
#include <thread>
#include <atomic>

// TcpServer —— 多Reactor TCP服务器
//
// 架构：1个boss Reactor + N个worker Reactor（muduo/Netty经典模式）
//
//   ┌─────────────┐
//   │  Boss线程    │  只做accept()，不处理I/O
//   │  bossloop_   │  accept得到clientfd后轮询分给某个worker
//   └──────┬───────┘
//          │ 通过addtask()分发新连接
//     ┌────┼────┬────┐
//     ▼    ▼    ▼    ▼
//   ┌───┐┌───┐┌───┐┌───┐
//   │ W0││ W1││ W2││...│   每个worker一个线程，一个独立Epoll
//   │   ││   ││   ││   │   负责客户端fd的读写事件
//   └───┘└───┘└───┘└───┘
//
// 对比单Reactor(版本10)：
//   单Reactor：accept + 所有client I/O 都在同1个线程+1个epoll
//   多Reactor：accept在boss线程，client I/O分散到N个worker线程
//   优势：充分利用多核CPU，单client阻塞不影响其他client
class TcpServer
{
public:
    // ip: 监听IP  port: 监听端口  workerCount: worker线程数(默认3)
    TcpServer(const std::string &ip, uint16_t port, int workerCount = 3);
    ~TcpServer();

    void start();   // 启动worker线程 + boss事件循环（阻塞主线程）
    void stop();    // 停止所有线程

private:
    // boss收到新连接时的回调：accept → 轮询选worker → addtask给worker注册clientfd
    void onnewconnection();

    // 轮询选择一个worker EventLoop（原子递增nextworker_实现负载均衡）
    EventLoop* pickworker();

    // 为客户端Channel创建关闭回调（断开时清理Channel和Socket）
    static std::function<void()> makeclosecallback(Channel *clientch, Socket *clientsock);

    // ===== Boss Reactor（主线程） =====
    EventLoop *bossloop_;           // boss事件循环，只监听listenfd的EPOLLIN
    Socket servsock_;               // 服务端socket
    InetAddress servaddr_;          // 服务端地址
    Channel *servchannel_;          // listenfd对应的channel（注册在bossloop_->ep()）

    // ===== Worker Reactors（工作线程） =====
    std::vector<EventLoop*> workerloops_;   // worker事件循环数组
    std::vector<std::thread> threads_;      // worker线程数组（每个跑一个EventLoop::run()）

    int workerCount_;                       // worker数量
    std::atomic<int> nextworker_;           // 轮询序号（原子变量，boss线程写，无锁）
};
