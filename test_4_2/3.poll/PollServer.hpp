#pragma once

#include <iostream>
#include <memory>
#include <unistd.h>
#include <sys/poll.h>
#include "Log.hpp"
#include "Socket.hpp"

using namespace LogModule;
using namespace SocketModule;

// Poll 多路复用服务器
class PollServer
{
    const static int size = 4096; // 最大支持连接数
    const static int defaultfd = -1;

public:
    // 构造：初始化监听套接字
    PollServer(int port)
        : _listensock(std::make_unique<TcpSocket>()),
          _isrunning(false)
    {
        _listensock->BuildTcpSocketMethod(port);

        // 初始化pollfd数组
        for (int i = 0; i < size; i++)
        {
            _fds[i].fd = defaultfd;
            _fds[i].events = 0;
            _fds[i].revents = 0;
        }

        // 将监听fd加入数组,关注读事件
        _fds[0].fd = _listensock->Fd();
        _fds[0].events = POLLIN;
    }

    // 打印当前监控的 fd
    void PrintFd()
    {
        std::cout << "_fds[]: ";
        for (int i = 0; i < size; i++)
        {
            if (_fds[i].fd == defaultfd)
                continue;
            std::cout << _fds[i].fd << " ";
        }
        std::cout << "\r\n";
    }

    // 接受新连接
    void Accepter()
    {
        InetAddr client;
        std::shared_ptr<Socket> new_socket = _listensock->Accept(&client);
        if (new_socket == nullptr)
        {
            LOG(LogLevel::WARNING) << "accept failed";
            return;
        }

        int sockfd = new_socket->Fd();
        LOG(LogLevel::INFO) << "get a new link, sockfd: "
                            << sockfd << ", client is: " << client.StringAddr();

        // 找空位存入新 fd
        int pos = 0;
        for (; pos < size; pos++)
        {
            if (_fds[pos].fd == defaultfd)
                break;
        }

        if (pos == size)
        {
            LOG(LogLevel::WARNING) << "poll server full";
            close(sockfd);
        }
        else
        {
            // 将新连接加入 poll 监控
            _fds[pos].fd = sockfd;
            _fds[pos].events = POLLIN;
            _fds[pos].revents = 0;
        }
    }

    // 读取客户端数据
    void Recver(int pos)
    {
        char buffer[1024];
        ssize_t n = recv(_fds[pos].fd, buffer, sizeof(buffer) - 1, 0);

        if (n > 0)
        {
            buffer[n] = 0;
            std::cout << "client say@ " << buffer << std::endl;
        }
        else if (n == 0)
        {
            // 客户端断开,清理 fd
            LOG(LogLevel::INFO) << "clien quit...";
            close(_fds[pos].fd);
            _fds[pos].fd = defaultfd;
            _fds[pos].events = 0;
            _fds[pos].revents = 0;
        }
        else
        {
            // 客户端出错,清理 fd
            LOG(LogLevel::ERROR) << "recv error";
            close(_fds[pos].fd);
            _fds[pos].fd = defaultfd;
            _fds[pos].events = 0;
            _fds[pos].revents = 0;
        }
    }

    // 事件派发：区分监听fd / 通信fd
    void Dispatcher()
    {
        for (int i = 0; i < size; i++)
        {
            if (_fds[i].fd == defaultfd)
                continue;

            // 检测是否是读事件就绪
            if (_fds[i].revents & POLLIN)
            {
                if (_fds[i].fd == _listensock->Fd())
                    Accepter(); // 监听fd: 新连接
                else
                    Recver(i); // 通信fd：读数据
            }
        }
    }

    // 启动服务器
    void Start()
    {
        int timeout = -1; // -1 表示永久阻塞
        _isrunning = true;

        while (_isrunning)
        {
            PrintFd();
            // 调用 poll 等待事件
            int n = poll(_fds, size, timeout);

            switch (n)
            {
            case -1:
                LOG(LogLevel::ERROR) << "poll error";
                break;
            case 0:
                LOG(LogLevel::INFO) << "poll time out...";
                break;
            default:
                LOG(LogLevel::DEBUG) << "有事件就绪了..., n : " << n;
                Dispatcher(); // 处理就绪事件
                break;
            }
        }
        _isrunning = false;
    }

    // 停止服务
    void Stop()
    {
        _isrunning = false;
    }

    ~PollServer() {}

private:
    std::unique_ptr<Socket> _listensock; // 监听套接字
    bool _isrunning;                     // 运行状态
    struct pollfd _fds[size];            // poll 监控数组
};