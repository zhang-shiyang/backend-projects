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
// 回调函数类型：接收客户端消息和地址，返回响应字符串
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

    // 初始化: 创建socket + 绑定端口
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

        // 2. 绑定本机端口
        struct sockaddr_in local; // 出参
        bzero(&local, sizeof(local));
        local.sin_family = AF_INET;
        local.sin_port = htons(_port);
        local.sin_addr.s_addr = INADDR_ANY; // 绑定所有网卡

        if (bind(_sockfd, (struct sockaddr *)&local, sizeof(local)) < 0)
        {
            LOG(LogLevel::FATAL) << "bind error";
            exit(2);
        }
        LOG(LogLevel::INFO) << "bind success";
    }

    // 启动服务: 循环收发消息
    void Start()
    {
        _isrunning = true;
        char buffer[1024]; // 出参: 接收数据
        while (_isrunning)
        {
            struct sockaddr_in peer; // 出参: 发送方地址
            socklen_t len = sizeof(peer);

            // 接收数据
            ssize_t s = recvfrom(_sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&peer, &len);
            if (s <= 0)
                continue;

            buffer[s] = 0;
            InetAddr client(peer);
            LOG(LogLevel::INFO) << "[" << client.Ip() << ":" << client.Port() << "] " << buffer;

            // 回调处理 + 回发
            std::string result = _func(buffer, client); 
            sendto(_sockfd, result.c_str(), result.size(), 0, (struct sockaddr *)&peer, len);
        }
    }

    ~UdpServer()
    {
    }

private:
    int _sockfd;
    uint16_t _port;
    bool _isrunning;
    func_t _func;
};