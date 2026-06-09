#include "Epoll.h"

Epoll::Epoll()
{
    epollfd_=epoll_create(1);
    if(epollfd_==-1)
    {
        perror("epoll_create1");
        exit(-1);
    }
}

Epoll::~Epoll(){
    close(epollfd_);
}

// 从epoll中删除指定fd的监听
void Epoll::delfd(int fd){
    if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        perror("epoll_ctl(DEL) failed");
        // 不退出，客户端断连时fd可能已关闭
    }
}

// 更新channel在epoll红黑树中的状态
// 首次添加用EPOLL_CTL_ADD，后续修改用EPOLL_CTL_MOD
void Epoll::updatechannel(Channel* ch){
    epoll_event ev;
    ev.data.ptr=ch;           // data.ptr指向Channel对象，epoll_wait返回时通过它找回Channel
    ev.events=ch->events();   // 监听的事件类型（EPOLLIN/EPOLLET等）

    if(ch->inepoll()){
        // channel已在epoll中 → 修改监听事件
        if(epoll_ctl(epollfd_,EPOLL_CTL_MOD,ch->fd(),&ev)==-1){
            perror("epoll_ctl(MOD) failed");exit(-1);
        }
    }else{
        // channel不在epoll中 → 首次添加
        if(epoll_ctl(epollfd_,EPOLL_CTL_ADD,ch->fd(),&ev)==-1){
            perror("epoll_ctl(ADD) failed");exit(-1);
        }
        ch->setinepoll();  // 标记channel已在epoll中
    }
}

// 阻塞等待事件发生
// 返回值：有事件触发的Channel*数组
// 同时调用ch->setrevents()设置每个channel的已触发事件
std::vector<Channel*> Epoll::loop(int timeout){ 
    std::vector<Channel*> channels;
    int infds = epoll_wait(epollfd_, events_, MaxEvents, timeout);
    if (infds < 0) {
        perror("epoll_wait() failed");
        exit(-1);
    }
    if (infds == 0) {
        perror("epoll_wait()timeout\n");
        return channels;
    }
    
    for (int i = 0; i < infds; i++) {
        Channel* ch=(Channel*)events_[i].data.ptr;  // 取回Channel指针
        ch->setrevents(events_[i].events);           // 设置已触发的事件
        channels.push_back(ch);
    }
    
    return channels;
}
