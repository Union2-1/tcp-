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

//Epoll类
class Epoll
{ 
private:
    static const int MaxEvents=100;
    int epollfd_=-1;
    epoll_event events_[MaxEvents];
public:
    Epoll();//构造函数,创S建epollfd_;
    ~Epoll();//析构函数,关闭epollfd_;
    void addfd(int fd,uint32_t op);//把fd和他要监视的事件op添加到红黑树中;
    void delfd(int fd);//从epoll中删除文件描述符;
    //std::vector<epoll_event> loop(int timeout=-1);//运行epoll_wait,用容器vector返回监听到的事件;
    void updatechannel(Channel* ch);//把channel添加/更新到epoll中;
    std::vector<Channel*> loop(int timeout=-1);
};