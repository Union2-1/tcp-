#pragma once
#include<sys/epoll.h>
#include"Epoll.h"
#include"InetAddress.h"
#include"Socket.h"
#include<functional>

class Epoll;

// Channel类 —— 对fd和其epoll监听事件的封装
// 一个Channel对应一个fd（listenfd或clientfd），负责：
//   1. 管理fd在epoll中的监听事件（events_）和已触发事件（revents_）
//   2. 绑定读/写/关闭/错误回调函数
//   3. 在handleevent()中根据revents_分发到对应回调
//
// 与单Reactor版本的区别：
//   - 移除了newcconnection()（accept+分发逻辑改由TcpServer负责）
//   - 新增closecallback_用于处理连接断开时的清理
//   - 新增remove()用于从epoll中移除自己
class Channel
{ 
private:
    int fd_;                            // channel拥有的fd（一一对应）
    Epoll *ep_=nullptr;                 // 所属的epoll实例（多对一：多个channel可属于同一个epoll）
    bool inepoll_=false;                // 是否已在epoll红黑树中
    
    uint32_t events_=0;                 // 希望监听的事件（EPOLLIN/EPOLLET等）
    uint32_t revents_=0;               // epoll_wait返回时实际触发的事件

    std::function<void()> readcallback_;    // 读事件回调（listenfd→TcpServer::onnewconnection, clientfd→Channel::onmessage）
    std::function<void()> closecallback_;   // 关闭事件回调（clientfd断开时清理Channel/Socket）

public:
    Channel(int fd,Epoll *ep);
    ~Channel();

    int fd()const;                      // 获取fd
    void usset();                       // 启用边缘触发(EPOLLET)
    void enablereading();               // 让epoll监视fd读事件(EPOLLIN)

    void setinepoll();                  // 标记channel已加入epoll
    void setrevents(uint32_t ev);      // 设置已触发事件（由Epoll::loop()调用）
    bool inepoll()const;               // 是否已在epoll中
    uint32_t events()const;            // 获取监听事件
    uint32_t revents()const;           // 获取已触发事件

    void handleevent();                 // 事件分发：根据revents_调用readcallback_/closecallback_
    void onmessage();                   // 客户端消息处理：读缓冲区→回显(echo)

    void setreadcallback(std::function<void()> fn);    // 设置读事件回调
    void setclosecallback(std::function<void()> fn);   // 设置关闭事件回调
    
    void remove();                      // 从epoll中移除自己（调用epoll_ctl DEL）
};
