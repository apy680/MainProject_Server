/*  
    连接成功/失败发送: "LoginSucc"/"LoginFail"  
    注册成功/重名/失败发送: "RegstSucc"/"RegstReap"/"RegstFail"
*/
#include "Server.h"

Socket_epoll::~Socket_epoll()
{
    delete s; 
}

bool Socket_epoll::Create_ServerSocket()  //创建ServerSocket,bind,listen。成功返回true，失败返回false
{
    ServerSocket= socket(AF_INET, SOCK_STREAM, 0);
    if(ServerSocket<0){
        std::cerr<<"create socket error"<<std::endl;
        return false;
    }

    struct sockaddr_in serveraddr;
    serveraddr.sin_family= AF_INET;
    serveraddr.sin_port= htons(PORT);
    serveraddr.sin_addr.s_addr= INADDR_ANY;
    if(bind(ServerSocket, (sockaddr *)&serveraddr, sizeof(serveraddr)) <0){
        std::cerr<<"bind error"<<std::endl;
        close(ServerSocket);
        return false;
    }

    if(listen(ServerSocket, 10)<0){
        std::cerr<<"listen error"<<std::endl;
        close(ServerSocket);
        return false;
    }

    return true;
}


bool Socket_epoll::Epoll_and_MySQL_Init()  //初始化epoll并监听连接
{
    //初始化数据库
    s= new apy_MySql;
    bool ret= s->Connect_to_MySQL("User"); //连接MySQL，进入数据库User
    if(!ret){
        std::cerr<<"Connect_to_MySQL err"<<std::endl;
        delete s;
    }
    //创建表main_project(如果不存在)
    //注意c++多行字符串不能直接换行，可以进行拼接；引号内部的引号要用单引号。
    ret= s->Table_Create("CREATE TABLE IF NOT EXISTS main_project("
        "id INT AUTO_INCREMENT PRIMARY KEY,"
        "username VARCHAR(50) UNIQUE,"
        "password VARCHAR(50));");
    if(!ret){
        std::cerr<<"Table_Create err"<<std::endl;
    }

    //创建epoll
    epoll_fd= epoll_create1(0);
    if(epoll_fd<0){
        std::cerr<<"create epoll error"<<std::endl;
        return false;
    }

    //监听Server(新连接)
    struct epoll_event event;
    event.data.fd= ServerSocket;
    event.events= EPOLLIN;
    if(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, ServerSocket ,&event) <0){
        std::cerr<<"epoll ctl error"<<std::endl;
        return false;
    }
    return true;
}


//启动epoll_wait，监听新连接，连接成功后将clientsocket加入epoll，监听接收到的消息，并对消息进行处理
void Socket_epoll::EpollWait_MessageProcess()
{
    while(1)
    {
        struct epoll_event events[MAX_EVENTS];
        int event_num= epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        int num;

        for(int i=0; i<event_num; i++)
        {
            if(events[i].data.fd == ServerSocket) //监听到新连接
            {
                //accept
                struct sockaddr_in clientaddr;
                socklen_t addrlen= sizeof(clientaddr);
                int ClientSocket= accept(ServerSocket, (struct sockaddr*)&clientaddr, &addrlen);
                if(ClientSocket<0){
                    std::cerr<<"accept error"<<std::endl;
                    continue;
                }

                //监听接收到的clientsocket
                struct epoll_event event_client;
                event_client.data.fd= ClientSocket;
                event_client.events= EPOLLIN;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, ClientSocket, &event_client);

                //将接收到的clientsocket添加到map里
                myMap[ClientSocket]= "";

            }

            else //监听到客户端发来的消息
            {
                int ClientSocket= events[i].data.fd;

                if(myMap[ClientSocket] == "") //啥都没有，那么就是注册或登陆
                {
                    memset(read_buf, 0 ,sizeof(read_buf));
                    num= read(ClientSocket, read_buf, sizeof(read_buf));
                    read_buf[num]='\0';  //接收到之后一定要加结束符
                    if(num<=0){
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, ClientSocket, NULL);
                        myMap.erase(ClientSocket);  //注意erase写法
                        close(ClientSocket);
                        std::cout<<"a client close connect(1)"<<std::endl;
                        continue;
                    }
                    //假设协议规定，前六个字节是"login:"是登陆，"regst:"是注册
                    //数据格式: "login:username,password"
                    std::string username;
                    std::string password;

                    //解析username和password
                    std::string str(read_buf); //接受数据的string格式
                    size_t pos= str.find(',',6); //pos从0开始，这里表示从第7位开始找','所在的索引
                    if (pos != std::string::npos) {
                        // substr截取字符串，第一个参数是起始索引，第二个参数是长度
                        username = str.substr(6, pos-6);
                        password = str.substr(pos+1, str.length()-pos);
                    }
                    else  continue;
                    
                    if(strncmp(read_buf, "login:", 6)==0)  //登陆
                    {
                        //查username对应的password
                        sql::ResultSet *rs= s->Tabel_Selete("SELECT password FROM main_project " 
                            "WHERE username='"+sql::SQLString(username)+"'");

                        std::string password_real;  //查到的真实密码
                        if(rs->next())
                        {
                            password_real= rs->getString("password");
                        }

                        delete rs;

                        if(password_real == password)
                        {
                            std::cout<< username<< " 登陆成功"<< std::endl;
                            myMap[ClientSocket] = username;
                            std::string msg= "LoginSucc";
                            write(ClientSocket, msg.c_str(), msg.length());
                        }
                        else{
                            std::cout<<"用户名或密码错误"<< std::endl;
                            std::string msg= "LoginFail";
                            write(ClientSocket, msg.c_str(), msg.length());
                            continue;
                        }
                    }
                    else if(strncmp(read_buf, "regst:", 6)==0)  //注册
                    {
                        std::cout<<"debug 2"<<std::endl;
                        //增
                        int Ret= s->Tabel_In_De_Up(sql::SQLString("INSERT INTO main_project (username,password) VALUES ('")
                            + sql::SQLString(username) + "','" + sql::SQLString(password) + "');");  
                        std::cout<<"debug 3"<<std::endl;
                        if(Ret<0){
                            if(Ret==-2){
                                std::cout<<"用户名已存在"<<std::endl;
                                std::string msg= "RegstReap";
                                write(ClientSocket, msg.c_str(), msg.length());
                            }
                            else
                            {
                                std::cout<<"注册失败"<<std::endl;
                                std::string msg= "RegstFail";
                                write(ClientSocket, msg.c_str(), msg.length());
                            }
                            continue;
                        }
                        else 
                        {
                            std::cout<<"debug 4"<<std::endl;
                            std::cout<<"注册成功"<<std::endl;
                            std::string msg= "RegstSucc";
                            write(ClientSocket, msg.c_str(), msg.length());
                        }
                    }
                }

                else //接收消息  1024 bytes
                {
                    memset(read_buf, 0 ,sizeof(read_buf));
                    num= read(ClientSocket, read_buf, sizeof(read_buf));
                    read_buf[num]='\0';
                    if(num<=0)
                    {
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, ClientSocket, NULL);
                        myMap.erase(ClientSocket);
                        close(ClientSocket);
                        std::cout<<"a client close connect(2)"<<std::endl;
                        continue;
                    }
                    
                    std::string msg= '[' + myMap[ClientSocket] + "] : " + std::string(read_buf);

                    //把接收到的msg发给其他所有的client
                    for(const auto& i : myMap)
                    {
                        if(i.first != ClientSocket)
                        {
                            int num= write(i.first, msg.c_str(), msg.length()); //这里就不用判断其他client的断开情况了
                            std::cout<<num<<"  clientsocket: "<<i.first<<" msg:"<<msg<<std::endl;
                        }
                    }
                }
            }
        }    
    }

}