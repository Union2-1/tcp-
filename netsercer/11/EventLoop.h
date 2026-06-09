#pragma once
#include "Epoll.h"
#include <functional>
#include <mutex>
#include <vector>
#include <atomic>

// 事件循环类 —— 多Reactor架构的核心
// 每个Reactor = 一个EventLoop + 一个后台线程
//   boss EventLoop：只监听listenfd的读事件(accept)，运行在主线程
//   worker EventLoop：每个监听一组客户端fd的读写事件，各运行在独立线程
//
// 跨线程唤醒机制（boss → worker）：
//   1. boss通过addtask()向worker投递任务（如：注册新客户端fd）
//   2. addtask()写入eventfd唤醒阻塞在epoll_wait的worker线程
//   3. worker被唤醒后执行pendingTasks中所有待处理任务
class EventLoop {
public:
    EventLoop();      // 创建epoll实例 + eventfd(用于跨线程唤醒)
    ~EventLoop();     // 清理资源

    void run();       // 运行事件循环（阻塞当前线程，直到stop()被调用）
    void stop();      // 停止事件循环（可从其他线程调用）
    Epoll* ep();      // 获取epoll对象

    // 【多Reactor关键】跨线程提交任务
    // boss线程accept后调用此方法，把注册客户端fd到worker epoll的任务交给worker线程执行
    // 线程安全：内部加锁 + eventfd唤醒
    void addtask(std::function<void()> task);

private:
    void wakeup();              // 向eventfd写1字节，唤醒epoll_wait
    void handlewakeup();        // eventfd的回调：读空eventfd + 执行pendingTasks

    Epoll *ep_;                 // epoll实例（每个EventLoop有自己独立的epoll）
    std::atomic<bool> quit_;    // 退出标志，原子变量保证跨线程可见

    // ===== 跨线程唤醒机制（eventfd方案） =====
    int wakeupfd_;              // eventfd文件描述符
    Channel *wakeupchannel_;    // eventfd对应的Channel，注册在自身epoll中监听读事件

    std::mutex mutex_;          // 保护pendingTasks_的互斥锁
    std::vector<std::function<void()>> pendingTasks_;  // 待执行任务队列
};
