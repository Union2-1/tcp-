all:client tcpepoll

client:client.cpp
	g++ -g -o client client.cpp

# 多Reactor版本：链接时加 -lpthread（线程库）和 eventfd（在libc中，无需额外链接）
tcpepoll:tcpepoll.cpp InetAddress.cpp Socket.cpp Epoll.cpp Channel.cpp EventLoop.cpp TcpServer.cpp
	g++ -g -o tcpepoll tcpepoll.cpp InetAddress.cpp Socket.cpp Epoll.cpp Channel.cpp EventLoop.cpp TcpServer.cpp -lpthread

clean:
	rm -f client tcpepoll
