#pragma once
#include "Epoll.h"

// 事件循环
class EventLoop {
public:
    EventLoop();// 构造函数中创建epoll对象
    ~EventLoop();// 析构函数中销毁epoll对象
    void run();// 开始事件循环
    Epoll* ep();// 获取epoll对象
private:
    Epoll *ep_;
    std::vector<Channel*> activeChannels;
    bool quit;
};