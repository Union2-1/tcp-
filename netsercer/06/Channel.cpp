#include "Channel.h"


/*
class Channel

{ 
private:
    int fd_;//channel拥有的fd.channel和fd是一一对应关系
    Epoll *ep_=nullptr;//channel所使用的epoll对象,channel和epoll是多对一关系,
    bool inepoll_=false;//channel是否在epoll对象中,如果未添加,调用epoll_ctl()的时候用EPOLL_CTL_ADD,否则用EPOLL_CTL_MOD
    uint32_t events_=0;//fd所监听的事件,listenfd和clientfd监听读事件,clientfd可能监听写事件
    uint32_t revents_=0;//fd_已触发的事件,epoll_wait()返回的时候会设置
public:
    Channel(int fd,Epoll *ep);//构造函数
    ~Channel();//析构函数

    int fd()const;//获取fd
    void usset();//采用边缘触发
    void enablereading();//让epoll_wait()监视fd_的读事件

    void setinepoll();//把inepoll_设置为true
    void setevents(uint32_t ev);//设置revents_成员为ev
    bool inepoll()const;//返回inepoll_成员
    uint32_t events()const;//返回events_成员
    uint32_t revents()const;//返回revents_成员
};


*/
Channel::Channel(int fd,Epoll *ep):fd_(fd),ep_(ep){}
Channel::~Channel(){}
int Channel::fd()const{
    return fd_;
}
void Channel::usset(){
    events_=events_|EPOLLET;
};//采用边缘触发
void Channel::enablereading(){
    events_=events_|EPOLLIN;
    ep_->updatechannel(this);
};//让epoll_wait()监视fd_的读事件

void Channel::setinepoll(){
    inepoll_=true;
};//把inepoll_设置为true
void Channel::setrevents(uint32_t ev){
    revents_=ev;
};//设置revents_成员为ev
bool Channel::inepoll()const{
    return inepoll_;
};//返回inepoll_成员
uint32_t Channel::events()const{
    return events_;
};//返回events_成员
uint32_t Channel::revents()const{
    return revents_;
}//返回revents_成员