#include "iostream"
#include "Server.h"

int main()
{
    Socket_epoll *se= new Socket_epoll;

    se->Create_ServerSocket();
    se->Epoll_and_MySQL_Init();
    se->EpollWait_MessageProcess();

    delete se;
}