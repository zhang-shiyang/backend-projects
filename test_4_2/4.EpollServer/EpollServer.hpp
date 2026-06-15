#pragma once

#include <iostream>
#include <memory>
#include <unistd.h>
#include <sys/epoll.h>
#include "Log.hpp"
#include "Socket.hpp"

using namespace LogModule;
using namespace SocketModule;

// Epoll 多路复用服务器
class EpollServer
{
    const static int size = 64; // 最大就绪事件数
    const static int defaultfd = -1;

public:
    // 构造：初始化监听套接字 + epoll模型
    EpollServer(int port)
        : _listensock(std::make_unique<TcpSocket>()),
          _isrunning(false),
          _epfd(defaultfd)
    {
        // 1. 创建并初始化监听socket
        _listensock->BuildTcpSocketMethod(port); // 3

        // 2. 创建epoll实例
        _epfd = epoll_create(256);
        if (_epfd < 0)
        {
            LOG(LogLevel::FATAL) << "epoll_create error";
            exit(EPOLL_CREATE_ERR);
        }
        LOG(LogLevel::INFO) << "epoll_create success: " << _epfd; // 4

        // 3. 将监听fd加入epoll，关注读事件
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.fd = _listensock->Fd();

        int n = epoll_ctl(_epfd, EPOLL_CTL_ADD, _listensock->Fd(), &ev);
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "add listensockfd failed";
            exit(EPOLL_CTL_ERR);
        }
    }

    // 启动服务器
    void Start()
    {
        int timeout = -1; // -1：永久阻塞
        _isrunning = true;

        while (_isrunning)
        {
            // 等待就绪事件
            int n = epoll_wait(_epfd, _revs, size, timeout);

            switch (n)
            {
            case 0:
                LOG(LogLevel::DEBUG) << "timeout...";
                break;
            case -1:
                LOG(LogLevel::ERROR) << "epoll error";
                break;
            default:
                Dispatcher(n); // 处理就绪事件
                break;
            }
        }
        _isrunning = false;
    }

    // 事件派发：新连接 / 客户端消息
    void Dispatcher(int rnum)
    {
        LOG(LogLevel::DEBUG) << "event ready ...";
        for (int i = 0; i < rnum; i++)
        {
            int sockfd = _revs[i].data.fd;
            uint32_t revent = _revs[i].events;

            // 读事件就绪
            if (revent & EPOLLIN)
            {
                if (sockfd == _listensock->Fd())
                    Accepter(); // 监听fd：新连接
                else
                    Recver(sockfd); // 通信fd：读数据
            }
        }
    }

    // 接受新连接，并加入epoll
    void Accepter()
    {
        InetAddr client;
        std::shared_ptr<Socket> newSock = _listensock->Accept(&client);
        if (!newSock)
            return;

        int sockfd = newSock->Fd();
        LOG(LogLevel::INFO) << "get a new link, sockfd: "
                            << sockfd << ", client is: " << client.StringAddr();

        // 将新连接加入epoll监控
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.fd = sockfd;

        int n = epoll_ctl(_epfd, EPOLL_CTL_ADD, sockfd, &ev);
        if (n < 0)
        {
            LOG(LogLevel::WARNING) << "add sockfd failed";
        }
        else
        {
            LOG(LogLevel::INFO) << "epoll_ctl add sockfd success: " << sockfd;
        }
    }

    // 读取客户端数据
    void Recver(int sockfd)
    {
        char buffer[1024];
        ssize_t n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);

        if (n > 0)
        {
            buffer[n] = 0;
            std::cout << "client say@ " << buffer << std::endl;
        }
        else if (n == 0)
        {
            // 客户端断开: 从epoll移除并关闭fd
            LOG(LogLevel::INFO) << "client quit...";
            int m = epoll_ctl(_epfd, EPOLL_CTL_DEL, sockfd, nullptr);
            if (m > 0)
            {
                LOG(LogLevel::INFO) << "epoll_ctl remove sockfd success: " << sockfd;
            }
            close(sockfd);
        }
        else
        {
            // 客户端出错: 从epoll移除并关闭fd
            LOG(LogLevel::INFO) << "client quit...";
            int m = epoll_ctl(_epfd, EPOLL_CTL_DEL, sockfd, nullptr);
            if (m > 0)
            {
                LOG(LogLevel::INFO) << "epoll_ctl remove sockfd success: " << sockfd;
            }
            close(sockfd);
        }
    }

    // 停止服务
    void Stop()
    {
        _isrunning = false;
    }

    ~EpollServer()
    {
    }

private:
    std::unique_ptr<Socket> _listensock; // 监听套接字
    bool _isrunning;                     // 运行状态
    int _epfd;                           // epoll文件描述符
    struct epoll_event _revs[size];      // 就绪事件缓冲区
};