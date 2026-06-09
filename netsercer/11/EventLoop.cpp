#include "EventLoop.h"
#include <unistd.h>
#include <sys/eventfd.h>

EventLoop::EventLoop() : ep_(new Epoll), quit_(false)
{
    // 创建eventfd —— 用于跨线程唤醒
    // EFD_NONBLOCK：读操作非阻塞（防止在handlewakeup中阻塞）
    // EFD_CLOEXEC：exec时自动关闭（防止fd泄漏到子进程）
    wakeupfd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (wakeupfd_ == -1) {
        perror("eventfd() failed");
        exit(-1);
    }

    // 把eventfd注册到自己的epoll中，监听读事件
    // 当其他线程(如boss)调用addtask() → wakeup()写eventfd时，
    // 此处会触发EPOLLIN，从而唤醒epoll_wait()
    wakeupchannel_ = new Channel(wakeupfd_, ep_);
    wakeupchannel_->setreadcallback(
        std::bind(&EventLoop::handlewakeup, this));
    wakeupchannel_->enablereading();  // 注册到epoll并监听EPOLLIN
}

EventLoop::~EventLoop()
{
    delete wakeupchannel_;  // Channel析构前会从epoll中移除
    close(wakeupfd_);
    delete ep_;
}

void EventLoop::run()
{
    while (!quit_) {
        // 阻塞等待事件（包括普通fd的I/O事件和eventfd的唤醒事件）
        std::vector<Channel*> channels = ep_->loop();

        for (auto &ch : channels) {
            ch->handleevent();  // 根据revents_分发到具体回调（读/写/关闭/错误/唤醒）
        }
    }
}

void EventLoop::stop()
{
    quit_ = true;
    wakeup();  // 唤醒可能阻塞在epoll_wait中的线程，使其检查quit_标志
}

Epoll* EventLoop::ep()
{
    return ep_;
}

// 【多Reactor关键】跨线程提交任务
// 典型调用链：boss线程accept连接 → pickworker选一个worker →
//            worker->addtask(lambda: 创建Channel并注册到worker的epoll)
void EventLoop::addtask(std::function<void()> task)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pendingTasks_.push_back(std::move(task));
    }
    // 写完任务队列后唤醒worker线程（不持有锁时wakeup，避免锁竞争）
    wakeup();
}

// 写1字节到eventfd → 触发epoll_wait返回
// 可从任意线程调用（eventfd的write是线程安全的）
void EventLoop::wakeup()
{
    uint64_t one = 1;
    ssize_t n = write(wakeupfd_, &one, sizeof(one));
    (void)n;  // 忽略返回值，eventfd写失败不影响主逻辑
}

// eventfd有事件时的回调（在worker线程中执行）
// 步骤：1) 读空eventfd(重置为0)  2) 取出所有pendingTasks并执行
void EventLoop::handlewakeup()
{
    // 读空eventfd缓冲区（因为可能被多次wakeup，计数器>1）
    uint64_t one;
    while (read(wakeupfd_, &one, sizeof(one)) > 0) {
        // 一直读到EAGAIN，清空所有积压的唤醒通知
    }

    // 原子地取出所有待执行任务（swap后不持锁执行，减少锁持有时间）
    std::vector<std::function<void()>> tasks;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        tasks.swap(pendingTasks_);
    }

    // 执行所有跨线程投递的任务
    // 例：boss投递的注册新客户端fd到本worker epoll任务
    for (auto &task : tasks) {
        task();
    }
}
