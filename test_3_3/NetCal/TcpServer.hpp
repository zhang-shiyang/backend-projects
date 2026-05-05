#pragma once

#include <iostream>
#include <memory>
#include <sys/wait.h>
#include <functional>
#include "Log.hpp"
#include "Socket.hpp"

using namespace LogModule;
using namespace SocketModule;

// IO服务处理函数
using ioservice_t = std::function<void(std::shared_ptr<Socket> &sock, InetAddr &client)>;

// TCP服务端
class TcpServer
{
public:
    TcpServer(uint16_t port, ioservice_t service)
        : _port(port),
          _listensockptr(std::make_unique<TcpSocket>()), 
          _isrunning(false),
          _service(service)
    {
        _listensockptr->BuildTcpSocketMethod(_port);
    }

    // 启动服务器
    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            InetAddr client; // 客户端
            auto sock = _listensockptr->Accept(&client);
            if (!sock) 
                continue;

            LOG(LogLevel::DEBUG) << "accept success: " << client.StringAddr();

            // 多进程处理连接
            pid_t id = fork();
            if (id < 0)
            {
                LOG(LogLevel::FATAL) << "fork error";
                exit(FORK_ERR);
            }
            else if (id == 0) 
            {
                // 子进程关闭监听套接字
                _listensockptr->Close();

                // 孙子进程执行业务
                if (fork() > 0)
                    exit(OK);

                // 执行业务逻辑
                _service(sock, client);
                exit(OK);
            }
            else 
            {
                // 父进程关闭通信套接字
                sock->Close();
                // 等待子进程
                pid_t rid = ::waitpid(id, nullptr, 0);
            }
        }
        _isrunning = false;
    }

    ~TcpServer() {}

private:
    uint16_t _port;                         
    std::unique_ptr<Socket> _listensockptr; 
    bool _isrunning;
    ioservice_t _service; // 外部传入的业务处理函数
};