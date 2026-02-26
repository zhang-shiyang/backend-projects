#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cstring>
#include <cstdlib>
#include <string>
#include <functional>
#include "Log.hpp"
#include "InetAddr.hpp"

using namespace LogModule;

using func_t = std::function<std::string(const std::string &, InetAddr &)>;

const int defaultfd = -1;

class UdpServer
{
public:
    UdpServer(uint16_t port, func_t func)
        : _sockfd(defaultfd), _port(port), _isrunning(false), _func(func)
    {
    }

    void Init()
    {
        // 1. 创建套接字
        _sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (_sockfd < 0)
        {
            LOG(LogLevel::FATAL) << "create socket error!";
            exit(1);
        }
        LOG(LogLevel::INFO) << "create socket success, sockfd: " << _sockfd;

        // 2. 绑定socket信息, ip和端口
        // 2.1 填充sockaddr_in 结构体
        struct sockaddr_in local;     // 定义IPv4地址结构体
        bzero(&local, sizeof(local)); // 将结构体所有字节清零
        local.sin_family = AF_INET;   // 指定地址族为IPv4

        // 本地格式->网络序列
        local.sin_port = htons(_port);      // 将本地字节序的端口号转为网络字节序（大端序）
        local.sin_addr.s_addr = INADDR_ANY; // 绑定本机所有可用的IP地址（0.0.0.0）

        // socket文件描述符与IP+端口绑定
        int n = bind(_sockfd, (struct sockaddr *)&local, sizeof(local));
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "bind error";
            exit(2);
        }
        LOG(LogLevel::INFO) << "bind success, sockfd: " << _sockfd;
    }

    void Start()
    {
        _isrunning = true;
        // 服务器主循环：持续收发消息
        while (_isrunning)
        {
            char buffer[1024];
            struct sockaddr_in peer; // 客户端地址结构体
            socklen_t len = sizeof(peer);
            // 1. 接收客户端消息
            ssize_t s = recvfrom(_sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&peer, &len);
            if (s > 0)
            {
                InetAddr client(peer); // 解析客户端地址
                buffer[s] = 0;

                LOG(LogLevel::INFO) << "[" << client.Ip() << ":" << client.Port() << "] " << buffer;
                std::string result = _func(buffer,client); // 处理客户端消息
                // 2. 回传处理结果给客户端
                sendto(_sockfd, result.c_str(), result.size(), 0, (struct sockaddr *)&peer, len);
            }
        }
    }

    ~UdpServer()
    {
    }

private:
    int _sockfd;    // socket 文件描述符
    uint16_t _port; // 服务器端口号
    bool _isrunning;

    func_t _func; // 服务器的回调函数
};