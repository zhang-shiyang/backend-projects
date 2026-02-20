#pargma once

#include<iostream>

using namespace LogModule;

const int defaultfd=-1;

class UdpServer
{
public:
    UdpServer(const std::string& ip,uint16_t port)
    :_sockfd(defaultfd)
    ,_ip(ip)
    ,port(port)
    {}

    void Init()
    {
        // 1. 创建套接字(socket)
        _sockfd=socket(AF_INET,SOCK_DGRAM,0);
        if(_sockfd<0)
        {
            Log(LogLevel::FATAL)<<"create socket error!";
            exit(1);
        }
        Log(LogLevel::INFO)<<"create socket success, sockfd: "<<_sockfd;

        // 2. 绑定socket信息, ip和端口
        // 2.1 填充sockaddr_in 结构体
        struct sockaddr_in local;
        bzero(&local,sizeof(local));
        local.sin_family=AF_INET;
        // 本地格式->网络序列
        local.sin_port=htons(_port);
        locl
    }

    void Start()
    {
        
    }

    

    ~UdpServer()
    {

    }
private:
    int _sockfd; // socket 文件描述符
    uint16_t _port; // 服务器端口号
    std::string _ip; // 服务器 IP 地址（点分十进制字符串）
};