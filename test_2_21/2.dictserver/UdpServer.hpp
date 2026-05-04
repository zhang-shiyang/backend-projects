#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cstring>
#include <string>
#include <functional>
#include "Log.hpp"
#include "InetAddr.hpp"

using namespace LogModule;

// 回调函数类型: 处理客户端消息
using func_t = std::function<std::string(const std::string &, InetAddr &)>;

const int defaultfd = -1;

// UDP服务器封装
class UdpServer
{
public:
    UdpServer(uint16_t port, func_t func)
        : _sockfd(defaultfd),
          _port(port),
          _isrunning(false),
          _func(func)
    {
    }

    // 初始化服务器: 创建socket + 绑定端口
    void Init()
    {
        // 1. 创建UDP套接字
        _sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (_sockfd < 0)
        {
            LOG(LogLevel::FATAL) << "socket create error";
            exit(1);
        }
        LOG(LogLevel::INFO) << "socket create success: " << _sockfd;

        // 2. 绑定本机IP和端口
        struct sockaddr_in local;
        bzero(&local, sizeof(local));
        local.sin_family = AF_INET;
        local.sin_port = htons(_port);      // 端口转网络字节序
        local.sin_addr.s_addr = INADDR_ANY; // 绑定所有网卡

        int n = bind(_sockfd, (struct sockaddr *)&local, sizeof(local));
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "bind error";
            exit(2);
        }
        LOG(LogLevel::INFO) << "bind success, sockfd: " << _sockfd;
    }

    // 启动服务器: 循环接收 -> 处理 -> 回复
    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            char buffer[1024];
            struct sockaddr_in peer; // 客户端地址
            socklen_t len = sizeof(peer);

            // 1. 接收客户端消息
            ssize_t s = recvfrom(_sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&peer, &len);
            if (s > 0)
            {
                InetAddr client(peer);
                buffer[s] = 0;
                // 2. 调用回调函数处理业务
                std::string result = _func(buffer, client);
                // 3. 把处理结果发回客户端
                sendto(_sockfd, result.c_str(), result.size(), 0, (struct sockaddr *)&peer, len);
            }
        }
    }

    ~UdpServer()
    {
    }

private:
    int _sockfd;     // 套接字文件描述符
    uint16_t _port;  // 服务器端口
    bool _isrunning; // 运行状态
    func_t _func;    // 业务处理回调
};