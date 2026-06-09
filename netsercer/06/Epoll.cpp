#include "Epoll.h"


/*class Epoll
{ 
private:
    static const int MaxEvents=100;
    int epollfd_=-1;
    epoll_event events_[MaxEvents];
public:
    Epoll();//构造函数,创S建epollfd_;
    ~Epoll();//析构函数,关闭epollfd_;
    void addfd(int fd,uint32_t op);//把fd和他要监视的事件op添加到红黑树中;
    void delfd(int fd);//从epoll实例中删除fd
    std::vector<epoll_event> loop(int timeout=-1);//运行epoll_wait,用容器vector返回监听到的事件;
    
};*/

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
/*void Epoll::addfd(int fd,uint32_t op){
    epoll_event ev;
    ev.events = op ; // 添加 EPOLLET 边缘触发
    ev.data.fd = fd;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD,fd, &ev) < 0) {
        perror("epoll_ctl() failed");
        close(fd);
        close(epollfd_);
        exit(-1);
    }
}
void Epoll::delfd(int fd){
    if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        perror("epoll_ctl(DEL) failed");
        // 不退出程序，只是记录错误
    }
}
std::vector<epoll_event> Epoll::loop(int timeout){
    std::vector<epoll_event> evs;//
    int infds = epoll_wait(epollfd_, events_, MaxEvents, timeout);
    if (infds < 0) {
        perror("epoll_wait() failed");
        return evs;
    }
    if (infds == 0) {
        return evs;
    }
    
    for (int i = 0; i < infds; i++) {
        evs.push_back(events_[i]);
    }
    
    return evs;
}*/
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
        //evs.push_back(events_[i]);
        Channel* ch=(Channel*)events_[i].data.ptr;
        ch->setrevents(events_[i].events);
        channels.push_back(ch);
    }
    
    return channels;
}

void Epoll::updatechannel(Channel* ch){
    epoll_event ev;//声明事件的数据结构
    ev.data.ptr=ch;//指定Channel;   

    ev.events=ch->events();//指定事件
    if(ch->inepoll()){//如果已经在epoll中
        if(epoll_ctl(epollfd_,EPOLL_CTL_MOD,ch->fd(),&ev)==-1){
            perror("epoll_ctl(MOD) failed");exit(-1);
        }
    }else{//如果不在epoll中
        if(epoll_ctl(epollfd_,EPOLL_CTL_ADD,ch->fd(),&ev)==-1){
            perror("epoll_ctl(ADD) failed");exit(-1);
        }
        ch->setinepoll();//把channel的inepoll设置为true
    }
};//把channel添加/更新到epoll中;