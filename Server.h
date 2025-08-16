#ifndef __SOCKET_EPOLL
#define __SOCKET_EPOLL

#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <map>
#include <thread>
#include <mutex>
#include <sys/epoll.h>
#include "apy_MySql/apy_MySql.h" //MySql

#define PORT 9999
#define MAX_EVENTS 1010

class Socket_epoll
{
public: 
    ~Socket_epoll();
    bool Create_ServerSocket();  //创建ServerSocket,bind,listen。成功返回true，失败返回false
    bool Epoll_and_MySQL_Init();  //初始化epoll并监听连接
    //启动epoll_wait，监听新连接，连接成功后将clientsocket加入epoll，监听接收到的消息，并对消息进行处理
    void EpollWait_MessageProcess();  

private:
    int ServerSocket; 
    int epoll_fd;
    std::map<int, std::string> myMap; //存放连接的clientsocket和username
    char read_buf[1024];
    apy_MySql *s;  //数据库对象
};

#endif
