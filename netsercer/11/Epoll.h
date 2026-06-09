#pragma once
#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<errno.h>
#include<string.h>
#include<sys/epoll.h>
#include<vector>
#include<strings.h>
#include<cstdint>
#include"Channel.h"

class Channel;

// Epoll类 —— 封装epoll实例，一个Epoll对应一个epollfd
// 在多Reactor架构中：boss和每个worker各持有一个Epoll对象
class Epoll
{ 
private:
    static const int MaxEvents=100;
    int epollfd_=-1;                    // epoll文件描述符
    epoll_event events_[MaxEvents];     // epoll_wait返回的事件数组
public:
    Epoll();                            // 构造函数：创建epoll实例
    ~Epoll();                           // 析构函数：关闭epollfd
    
    int epollfd() const { return epollfd_; } // 获取epollfd（供Channel::remove()调用）
    
    void addfd(int fd,uint32_t op);     // 把fd和监视事件op添加到红黑树中
    void delfd(int fd);                 // 从epoll实例中删除fd（供Channel清理使用）
    
    // 更新channel在epoll中的监听状态（ADD或MOD）
    // channel->inepoll()为false则EPOLL_CTL_ADD，否则EPOLL_CTL_MOD
    void updatechannel(Channel* ch);
    
    // 运行epoll_wait()，返回有事件发生的Channel*数组
    // 同时设置每个Channel的revents（已触发的事件）
    std::vector<Channel*> loop(int timeout=-1);
};
