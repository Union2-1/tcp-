#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <errno.h>
#include <netinet/tcp.h>
#include "InetAddress.h"
#include "Socket.h"
#include "Epoll.h"
// 初始化服务端的监听端口

// 设置文件描述符为非阻塞


int main(int argc, char *argv[])
{
    if (argc != 3) { 
        printf("usage: ./ctcepoll port\n"); 
        return -1; 
    }

    Socket servsock(createnonblocking());
    InetAddress servaddr(argv[1], atoi(argv[2]));
    servsock.setkeepalive(true);
    servsock.setreuseaddr(true);
    servsock.settcpnodelay(true);
    servsock.setreuseport(true);
    servsock.bind(servaddr);
    servsock.listen();

    Epoll ep;
    Channel *servchannel=new Channel(servsock.fd(),&ep,true);
    servchannel->enablereading();
    while(true)      // 事件循环。
    {
        //std::vector<epoll_event> evs;    //存放epoll_wait()返回事件。
        std::vector<Channel *> channels=ep.loop();    //等待监视的fd有事件发生。

        for(auto &ch:channels)
        {   
            ch->handleevent(&servsock);
            /*if(ch->revents() & EPOLLRDHUP)
            {
                printf("client(eventfd=%d) disconnected.\n",ch->fd());
                close(ch->fd());    //关闭客户端的fd。
            }
            else if(ch->revents() & (EPOLLIN|EPOLLPRI))  //接收缓冲区中有数据可以读。
            {
                if(ch==servchannel)  //如果是listenfd有事件，表示有新的客户端连上来。
                {
                    InetAddress clientaddr;    //客户端的地址和协议。
                    //注意，clientsock只能new出来，不能在栈上，否则析构函数会关闭fd。
                    //还有，这里new出来的对象没有释放，这个问题以后再解决。
                    Socket *clientsock=new Socket(servsock.accept(clientaddr));
                    
                    printf("accept client(fd=%d,ip=%s,port=%d) ok.\n",clientsock->fd(),clientaddr.ip(),clientaddr.port());

                    //为新客户端连接准备读事件，并添加到epoll中。
                    // 客户端连上来的fd采用边缘触发。
                    Channel *clientchannel=new Channel(clientsock->fd(),&ep,false);
                    clientchannel->usset();
                    clientchannel->enablereading();
                }
                else                 //如果是客户端连接的fd有事件。
                {
                    char buffer[1024];
                    while(true)      //由于使用非阻塞IO，一次读取buffer大小数据，直到全部的数据读取完毕。
                    {
                        bzero(&buffer, sizeof(buffer));
                        ssize_t nread = read(ch->fd(), buffer, sizeof(buffer));
                        if(nread > 0)    //成功的读取到了数据。
                        {
                            //把接收到的报文内容原封不动的发回去。
                            printf("recv(eventfd=%d):%s\n",ch->fd(),buffer);
                            send(ch->fd(),buffer,nread,0);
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
                            printf("client(eventfd=%d) disconnected.\n",ch->fd());
                            close(ch->fd());    //关闭客户端的fd。
                            break;
                        }
                    }   
                }
            }
            else if(ch->revents() & EPOLLOUT)       //有数据需要写，暂时没有代码，以后再说。
            {

            }
            else                                    //其它事件，都视为错误。
            {
                printf("client(eventfd=%d) error.\n",ch->fd());
                close(ch->fd());    //关闭客户端的fd。
            }*/
        }
    }

    // Epoll析构函数会自动关闭epollfd_
}