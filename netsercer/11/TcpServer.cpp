#include "TcpServer.h"
#include <functional>

TcpServer::TcpServer(const std::string &ip, uint16_t port, int workerCount)
    : servsock_(createnonblocking())    // 创建非阻塞listen socket
    , servaddr_(ip, port)
    , workerCount_(workerCount)
    , nextworker_(0)
{
    // ===== 1. 创建boss EventLoop =====
    bossloop_ = new EventLoop();

    // ===== 2. 配置服务端socket =====
    servsock_.setkeepalive(true);
    servsock_.setreuseaddr(true);
    servsock_.settcpnodelay(true);
    servsock_.setreuseport(true);       // 端口复用（配合多进程时使用，这里保留）
    servsock_.bind(servaddr_);
    servsock_.listen();

    // ===== 3. 创建listenfd的Channel（属于boss epoll） =====
    servchannel_ = new Channel(servsock_.fd(), bossloop_->ep());
    servchannel_->usset();  // listenfd用边缘触发
    // boss只做accept：读事件回调 = onnewconnection
    servchannel_->setreadcallback(
        std::bind(&TcpServer::onnewconnection, this));

    printf("TcpServer created: %s:%d, workers=%d\n", ip.c_str(), port, workerCount_);

    // ===== 4. 创建worker EventLoops =====
    // 每个worker有独立的epoll实例，将运行在独立线程中
    for (int i = 0; i < workerCount_; i++) {
        EventLoop *worker = new EventLoop();
        workerloops_.push_back(worker);
        printf("  Worker[%d] created\n", i);
    }
}

TcpServer::~TcpServer()
{
    // 清理顺序：先停event loop，再join线程，最后释放资源
    stop();

    delete servchannel_;
    delete bossloop_;
    for (auto wl : workerloops_) {
        delete wl;
    }
    // servsock_在析构时自动close
}

// 启动服务器
// 步骤：1) 启动所有worker线程  2) boss事件循环跑在主线程（阻塞）
void TcpServer::start()
{
    // ===== 1. 先启动worker线程 =====
    // 必须在boss loop开始前启动，确保accept来的新连接能立即被worker处理
    for (int i = 0; i < workerCount_; i++) {
        threads_.emplace_back([this, i]() {
            printf("Worker[%d] thread started.\n", i);
            workerloops_[i]->run();  // worker线程跑自己的事件循环（阻塞在epoll_wait）
            printf("Worker[%d] thread stopped.\n", i);
        });
    }

    // ===== 2. boss事件循环在主线程运行 =====
    // 先把listenfd注册到boss epoll，然后进入事件循环
    servchannel_->enablereading();   // 注册EPOLLIN到boss epoll
    printf("Boss loop running on main thread...\n");
    bossloop_->run();                // 阻塞在这里，处理accept事件

    // 退出时等待所有worker线程
    for (auto &t : threads_) {
        if (t.joinable()) t.join();
    }
}

// 停止服务器
void TcpServer::stop()
{
    // 先停boss（可能被信号触发），再停所有worker
    if (bossloop_) bossloop_->stop();
    for (auto wl : workerloops_) {
        wl->stop();
    }
}

// 【多Reactor关键】boss的accept回调
// 触发时机：listenfd有EPOLLIN事件（新客户端连接到达）
// 处理流程：
//   1. accept() 取出客户端连接
//   2. pickworker() 轮询选一个worker
//   3. worker->addtask() 把创建Channel+注册到worker epoll的任务投递过去
void TcpServer::onnewconnection()
{
    InetAddress clientaddr;

    // accept客户端连接
    // 注意：clientsock必须new（不能栈变量），因为要传给worker线程异步处理
    Socket *clientsock = new Socket(servsock_.accept(clientaddr));

    printf("accept client(fd=%d,ip=%s,port=%d) ok.\n",
           clientsock->fd(), clientaddr.ip(), clientaddr.port());

    // 轮询选一个worker（原子递增，无锁实现）
    EventLoop *worker = pickworker();

    // 向worker投递任务：在worker线程中创建Channel并注册到worker的epoll
    // 这个lambda在worker线程的EventLoop::handlewakeup()中被执行
    worker->addtask([clientsock, worker]() {
        // === 以下代码在worker线程中执行 ===

        // 创建客户端Channel，绑定到worker的epoll
        Channel *clientchannel = new Channel(clientsock->fd(), worker->ep());

        // 设置读回调：收到数据时 → onmessage() 回显
        clientchannel->setreadcallback(
            std::bind(&Channel::onmessage, clientchannel));

        // 设置关闭回调：客户端断开时清理Channel和Socket
        clientchannel->setclosecallback(
            TcpServer::makeclosecallback(clientchannel, clientsock));

        // 边缘触发 + 注册读写事件到worker epoll
        clientchannel->usset();
        clientchannel->enablereading();   // → worker->ep()->updatechannel(this)

        printf("  Worker thread: client fd=%d registered.\n", clientsock->fd());
    });
}

// 轮询选择worker：原子递增计数器，取模得到worker下标
// 简单高效的负载均衡策略（各worker分配连接数基本均匀）
EventLoop* TcpServer::pickworker()
{
    int idx = nextworker_.fetch_add(1, std::memory_order_relaxed) % workerCount_;
    return workerloops_[idx];
}//未懂

// 创建客户端断开时的清理回调
// 注意：函数签名返回function<void()>，可以安全绑定Channel和Socket指针
std::function<void()> TcpServer::makeclosecallback(Channel *clientch, Socket *clientsock)
{
    return [clientch, clientsock]() {
        clientch->remove();       // 从worker epoll中删除
        delete clientch;          // 释放Channel
        delete clientsock;        // 释放Socket（其析构函数close fd）
    };
}
