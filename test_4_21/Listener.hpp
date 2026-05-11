#pragma once

#include <iostream>
#include <memory>
#include "Common.hpp"
#include "Socket.hpp"
#include "Epoller.hpp"
#include "Connection.hpp"
#include "Channel.hpp"

using namespace SocketModule;

// 监听接收器: 专门处理新连接
class Listener : public Connection
{
public:
    Listener(int port = defaultport)
        : _port(port),
          _listensock(std::make_unique<TcpSocket>())
    {
        _listensock->BuildTcpSocketMethod(_port); // 创建监听套接字
        SetEvent(EPOLLIN | EPOLLET);              // ET模式监听读事件
        SetNonBlock(_listensock->Fd());           // 设置非阻塞
    }

    ~Listener()
    {
    }

    // 读事件：处理新连接
    void Recver() override
    {
        InetAddr client;
        while (true)
        {
            std::shared_ptr<Socket> newsock = _listensock->Accept(&client);
            if (!newsock)
                return;

            int sockfd = newsock->Fd();
            if (sockfd == ACCEPT_ERR)
                break;
            if (sockfd == ACCEPT_CONTINUE)
                continue;
            if (sockfd == ACCEPT_DONE)
                break;

            // 建立新连接, 封装成 Channel
            std::shared_ptr<Connection> conn = std::make_shared<Channel>(sockfd, client);
            conn->SetEvent(EPOLLIN | EPOLLET);
            if (_handler != nullptr)
                conn->RegisterHandler(_handler);

            // 加入 Reactor 管理
            GetOwner()->AddConnection(conn);
        }
    }

    // 监听套接字不需要写事件
    void Sender() override
    {
    }

    // 监听套接字异常处理
    void Excepter() override
    {
    }

    // 获取监听 fd
    int GetSockFd() override
    {
        return _listensock->Fd();
    }

private:
    int _port;                           // 监听端口
    std::unique_ptr<Socket> _listensock; // 监听套接字
};