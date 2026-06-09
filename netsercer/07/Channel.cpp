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
Channel::Channel(int fd,Epoll *ep,bool islisten):fd_(fd),ep_(ep),islisten_(islisten){}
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
void Channel::handleevent(Socket *servsock){
        if(revents_ & EPOLLRDHUP)
        {
            printf("client(eventfd=%d) disconnected.\n",fd_);
            close(fd_);    //关闭客户端的fd。
        }
        else if(revents_ & (EPOLLIN|EPOLLPRI))  //接收缓冲区中有数据可以读。
        {
            if(islisten_)  //如果是listenfd有事件，表示有新的客户端连上来。
            {
                InetAddress clientaddr;    //客户端的地址和协议。
                //注意，clientsock只能new出来，不能在栈上，否则析构函数会关闭fd。
                //还有，这里new出来的对象没有释放，这个问题以后再解决。
                Socket *clientsock=new Socket(servsock->accept(clientaddr));
            
                printf("accept client(fd=%d,ip=%s,port=%d) ok.\n",clientsock->fd(),clientaddr.ip(),clientaddr.port());
                //为新客户端连接准备读事件，并添加到epoll中。
                // 客户端连上来的fd采用边缘触发。
                Channel *clientchannel=new Channel(clientsock->fd(),ep_,false);
                clientchannel->usset();
                clientchannel->enablereading();
            }
            else                 //如果是客户端连接的fd有事件。
            {
                char buffer[1024];
                while(true)      //由于使用非阻塞IO，一次读取buffer大小数据，直到全部的数据读取完毕。
                {
                    bzero(&buffer, sizeof(buffer));
                    ssize_t nread = read(fd_, buffer, sizeof(buffer));
                    if(nread > 0)    //成功的读取到了数据。
                    {
                        //把接收到的报文内容原封不动的发回去。
                        printf("recv(eventfd=%d):%s\n",fd_,buffer);
                        send(fd_,buffer,nread,0);
                    }
                    else if (nread == -1 && errno == EINTR)//读取数据的时候被信号中断，继续读取。
                    {
                        continue;
                    }
                    else if (nread == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK)))//全部的数据已读取完毕。
                    {
                        break;
                    }
                    else if (nread == 0) //客户端连接已断开。
                    {
                        printf("client(eventfd=%d) disconnected.\n",fd_);
                        close(fd_);    //关闭客户端的fd。
                        break;
                    }
                }   
            }
        }
        else if(revents_& EPOLLOUT)       //有数据需要写，暂时没有代码，以后再说。
        {


        }
        else                                    //其它事件，都视为错误。
        {
            printf("client(eventfd=%d) error.\n",fd_);
    
            close(fd_);    //关闭客户端的fd。
      
        }
}