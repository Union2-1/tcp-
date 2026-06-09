#include "Channel.h"

Channel::Channel(int fd,Epoll *ep):fd_(fd),ep_(ep){}
Channel::~Channel(){
    // 注意：析构时自动close(fd_)，如果不想关闭fd需要提前detach
    // 这里保持简单，由外部管理fd生命周期
}

int Channel::fd()const{
    return fd_;
}

void Channel::usset(){
    events_=events_|EPOLLET;    // 边缘触发模式：只在状态变化时通知，需循环读取直到EAGAIN
}

void Channel::enablereading(){
    events_=events_|EPOLLIN;    // 监听读事件
    ep_->updatechannel(this);   // 把channel加入/更新到epoll红黑树
}

void Channel::setinepoll(){
    inepoll_=true;
}

void Channel::setrevents(uint32_t ev){
    revents_=ev;
}

bool Channel::inepoll()const{
    return inepoll_;
}

uint32_t Channel::events()const{
    return events_;
}

uint32_t Channel::revents()const{
    return revents_;
}

// 从epoll中移除该channel（用于客户端断开时清理）
void Channel::remove(){
    if(inepoll_){
        ep_->delfd(fd_);        // epoll_ctl(EPOLL_CTL_DEL)
        inepoll_=false;
    }
}

// 事件分发函数 —— epoll_wait返回后由EventLoop::run()调用
// 根据revents_的类型分发到不同处理分支：
//   EPOLLRDHUP → 客户端断开
//   EPOLLIN    → 读事件（listenfd则accept，clientfd则读数据）
//   其他       → 错误
void Channel::handleevent(){
    // EPOLLRDHUP：对端关闭连接（read返回0）或半关闭
    if(revents_ & EPOLLRDHUP)
    {
        printf("client(eventfd=%d) disconnected.\n",fd_);
        if(closecallback_) closecallback_();  // 通知上层清理（TcpServer会delete Channel/Socket）
        close(fd_);
    }
    // EPOLLIN | EPOLLPRI：有数据可读（或listenfd有新连接）
    else if(revents_ & (EPOLLIN|EPOLLPRI))
    {
        readcallback_();  // listenfd→TcpServer::onnewconnection  clientfd→Channel::onmessage
    }
    // EPOLLOUT：写缓冲区可用（暂未使用）
    else if(revents_& EPOLLOUT)
    {
        // TODO: 写完成回调
    }
    // 其他事件视为错误
    else
    {
        printf("client(eventfd=%d) error.\n",fd_);
        if(closecallback_) closecallback_();
        close(fd_);
    }
}

// 处理客户端消息 —— 循环读取直到EAGAIN（边缘触发模式要求）
// 读到的数据原样发回（echo服务）
void Channel::onmessage(){
    char buffer[1024];
    while(true)      // 边缘触发：必须读到EAGAIN才能停
    {
        bzero(&buffer, sizeof(buffer));
        ssize_t nread = read(fd_, buffer, sizeof(buffer));
        if(nread > 0)    // 成功读到数据 → echo回显
        {
            printf("recv(eventfd=%d):%s\n",fd_,buffer);
            send(fd_,buffer,nread,0);
        }
        else if (nread == -1 && errno == EINTR)// 被信号中断 → 继续读
        {
            continue;
        }
        else if (nread == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK)))// 数据读完 → 退出循环
        {
            break;
        }
        else if (nread == 0) // 对端关闭连接(read返回0)
        {
            printf("client(eventfd=%d) disconnected.\n",fd_);
            if(closecallback_) closecallback_();
            close(fd_);
            break;
        }
    }   
}

void Channel::setreadcallback(std::function<void()> fn){
    readcallback_=fn;
}

void Channel::setclosecallback(std::function<void()> fn){
    closecallback_=fn;
}
