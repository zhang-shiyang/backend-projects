#pragma once

#include <iostream>
#include <memory>
#include <sys/wait.h>
#include <functional>
#include "Socket.hpp"
#include "Log.hpp"

using namespace SocketModule;
using namespace LogModule;

// IO服务处理函数类型: 接收已连接的套接字+客户端地址, 封装具体业务逻辑
// 解耦: 服务端只负责网络连接, 具体IO处理逻辑由外部传入
using ioservice_t = std::function<void(std::shared_ptr<Socket> &sock, InetAddr &client)>;

// TCP服务端类
class TcpServer
{
public:
    TcpServer(uint16_t port, ioservice_t service)
        : _port(port),
          _listensockptr(std::make_unique<TcpSocket>()), // 创建监听套接字智能指针
          _isrunning(false)
    {
        // 一键完成TCP服务端套接字初始化: 创建+绑定+监听
        _listensockptr->BuildTcpSocketMethod(_port);
    }

    // 启动服务端: 循环(监听->接受连接->处理请求)
    void Start(ioservice_t callback)
    {
        _isrunning = true;
        while (_isrunning) 
        {
            InetAddr client; // 存储客户端地址
            // 阻塞接受客户端连接: 返回新的套接字, 填充客户端地址
            auto sock = _listensockptr->Accept(&client); 
            if (sock == nullptr) // 接收连接失败, 跳过本次循环
            {
                continue;
            }
            LOG(LogLevel::DEBUG) << "accept success ..."<<client.StringAddr();

            // 多进程处理客户端请求: 父进程监听, 子进程处理具体通信
            pid_t id = fork();
            if (id < 0) // fork失败
            {
                LOG(LogLevel::FATAL) << "fork error ...";
                // excepter(sock);
                exit(FORK_ERR);
            }
            else if (id == 0) // 子进程: 处理客户端通信
            {
                // 子进程无需监听套接字, 关闭以释放资源
                _listensockptr->Close(); 

                // 二次fork: 创建孙子进程(孤儿进程)处理业务, 子进程直接退出
                // 目的: 避免子进程成为僵尸进程, 孙子进程由init进程接管
                if (fork() > 0)
                    exit(OK);
                
                // 孙子进程执行业务, 调用外部传入的处理函数
                callback(sock, client);
                exit(OK); // 业务处理完成, 退出孙子进程
            }
            else // 父进程: 继续监听新连接
            {   
                // 父进程无需通信套接字, 关闭以释放资源
                sock->Close();
                // 等待子进程退出(回收子进程资源, 避免僵尸进程)
                pid_t rid = ::waitpid(id, nullptr, 0);
            }
        }
        _isrunning = false; // 服务停止
    }
    ~TcpServer() {}

private:
    uint16_t _port; // 服务端监听端口
    std::unique_ptr<Socket> _listensockptr; // 监听套接字智能指针(自动释放资源)
    bool _isrunning;

    // func_t excepter; 服务器异常的回调
};