#pragma once

#include <iostream>
#include <string>
#include <memory>
#include <functional>
#include <sys/types.h>
#include <sys/socket.h>

#include "Log.hpp"
#include "Common.hpp"
#include "InetAddr.hpp"
#include "Connection.hpp"

using namespace LogModule;

#define SIZE 1024

// Channel: 客户端连接通道
// 负责：非阻塞读写 + 缓冲区管理 + 事件处理
class Channel : public Connection
{
public:
    Channel(int sockfd, const InetAddr &client)
        : _sockfd(sockfd),
          _client_addr(client)
    {
        SetNonBlock(_sockfd); // ET模式必须非阻塞
    }

    // 读事件处理
    void Recver() override
    {
        char buffer[SIZE];
        while (true)
        {
            ssize_t n = recv(_sockfd, buffer, sizeof(buffer) - 1, 0);
            if (n > 0)
            {
                buffer[n] = 0;
                _inbuffer += buffer; // 数据放入读缓冲区
            }
            else if (n == 0)
            {
                Excepter(); // 对端关闭
                return;
            }
            else
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    break; // 数据读完
                else if (errno == EINTR)
                    continue; // 被信号中断，重试
                else
                {
                    Excepter(); // 真正出错
                    return;
                }
            }
        }

        LOG(LogLevel::DEBUG) << "Channel: Inbuffer:\n"
                             << _inbuffer;

        // 调用业务回调, 生成响应
        if (!_inbuffer.empty())
        {
            _outbuffer += _handler(_inbuffer);
            _inbuffer.clear();
        }

        // 有数据要发送，主动触发发送
        if (!_outbuffer.empty())
        {
            Sender();
        }
    }

    // 写事件处理
    void Sender() override
    {
        while (true)
        {
            ssize_t n = send(_sockfd, _outbuffer.c_str(), _outbuffer.size(), 0);
            if (n > 0)
            {
                _outbuffer.erase(0, n); // 移除已发送数据
                if (_outbuffer.empty())
                    break;
            }
            else if (n == 0)
                break;
            else
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    break; // 发送缓冲区满，下次再发
                if (errno == EINTR)
                    continue;
                else
                {
                    Excepter();
                    return;
                }
            }
        }

        // 根据缓冲区是否为空，动态开关写事件
        if (!_outbuffer.empty())
            GetOwner()->EnableReadWrite(_sockfd, true, true); // 监听写
        else
            GetOwner()->EnableReadWrite(_sockfd, true, false); // 关闭写
    }

    // 异常处理: 关闭连接
    void Excepter() override
    {
        GetOwner()->DelConnection(_sockfd);
    }

    // 获取套接字
    int GetSockFd() override
    {
        return _sockfd;
    }

    // 获取读缓冲区
    std::string &Inbuffer()
    {
        return _inbuffer;
    }

    // 追加数据到写缓冲区
    void AppendOutBuffer(const std::string &out)
    {
        _outbuffer += out;
    }

    ~Channel()
    {
    }

private:
    int _sockfd;
    std::string _inbuffer;  // 读缓冲区
    std::string _outbuffer; // 写缓冲区
    InetAddr _client_addr;  // 客户端地址
};