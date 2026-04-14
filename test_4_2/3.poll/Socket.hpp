#pragma once

#include <iostream>
#include <string>
#include <unistd.h>
#include <cstdlib>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "Common.hpp"
#include "Log.hpp"
#include "InetAddr.hpp"

namespace SocketModule
{
    using namespace LogModule;
    const static int gbacklog = 16; // listen最大挂起连接数

    // 模版方法模式
    class Socket
    {
    public:
        virtual ~Socket() {}
        virtual void SocketOrDie() = 0;
        virtual void BindOrDie(uint16_t port) = 0;
        virtual void ListenOrDie(int backlog) = 0;
        virtual std::shared_ptr<Socket> Accept(InetAddr *client) = 0;
        virtual void Close() = 0;
        virtual int Recv(std::string *out) = 0;
        virtual int Send(const std::string &message) = 0;
        virtual int Connect(const std::string &server_ip, uint16_t port) = 0;
        virtual int Fd() = 0;

    public:
        // 初始化TCP服务端套接字
        void BuildTcpSocketMethod(uint16_t port, int backlog = gbacklog)
        {
            SocketOrDie();
            BindOrDie(port);
            ListenOrDie(backlog);
        }

        // 初始化TCP客户端套接字
        void BuildTcpClientSocketMethod()
        {
            SocketOrDie();
        }
    };

    const static int defaultfd = -1;

    class TcpSocket : public Socket
    {
    public:
        TcpSocket() : _sockfd(defaultfd)
        {
        }

        TcpSocket(int fd) : _sockfd(fd)
        {
        }

        ~TcpSocket()
        {
        }

        // 创建套接字文件
        void SocketOrDie() override
        {
            _sockfd = ::socket(AF_INET, SOCK_STREAM, 0); // 创建TCP套接字
            if (_sockfd < 0)
            {
                LOG(LogLevel::FATAL) << "socket error";
                exit(SOCKET_ERR);
            }
            // 允许端口快速复用
            int opt = 1;
            setsockopt(_sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
            LOG(LogLevel::INFO) << "socket success: " << _sockfd;
        }

        // 绑定套接字到端口
        void BindOrDie(uint16_t port) override
        {
            InetAddr localaddr(port);                                                // 创建绑定本地所有IP，指定port的地址对象
            int n = ::bind(_sockfd, localaddr.NetAddrPtr(), localaddr.NetAddrLen()); // 绑定套接字到指定地址
            if (n < 0)
            {
                LOG(LogLevel::FATAL) << "bind error";
                exit(BIND_ERR);
            }
            LOG(LogLevel::INFO) << "bind success";
        }

        // 监听端口
        void ListenOrDie(int backlog) override
        {
            int n = ::listen(_sockfd, backlog); // 让套接字进入监听状态，backlog是连接队列长度
            if (n < 0)
            {
                LOG(LogLevel::FATAL) << "listen error";
                exit(LISTEN_ERR);
            }
            LOG(LogLevel::INFO) << "listen success";
        }

        // 接受客户端连接
        std::shared_ptr<Socket> Accept(InetAddr *client) override
        {
            struct sockaddr_in peer; // 用于存储客户端地址的对象
            socklen_t len = sizeof(peer);
            int fd = ::accept(_sockfd, CONV(peer), &len); // 阻塞等待客户端连接
            if (fd < 0)
            {
                LOG(LogLevel::WARNING) << "accept warning ...";
                return nullptr;
            }
            client->SetAddr(peer);                  // 把客户端地址存入peer对象
            return std::make_shared<TcpSocket>(fd); // 返回新连接的TcpSocket智能指针, 自动管理fd生命周期
        }

        // 从套接字接受数据，传入字符串
        int Recv(std::string *out) override
        {
            char buffer[1024];                                          // 接收缓冲区
            ssize_t n = ::recv(_sockfd, buffer, sizeof(buffer) - 1, 0); // 从套接字读取数据到缓冲区, 0表示阻塞读取
            if (n > 0)
            {
                buffer[n] = 0;
                *out += buffer; // 把读取的数据追加到输出字符串
            }
            return n; // 返回读取的字节数(n=0对方关闭连接，n<0读取失败)
        }

        // 向套接字发送数据
        int Send(const std::string &message) override
        {
            return send(_sockfd, message.c_str(), message.size(), 0); // 向套接字发送字符串,返回实际发送的字节数
        }

        // 连接指定IP+端口的服务端
        int Connect(const std::string &server_ip, uint16_t port) override
        {
            InetAddr server(server_ip, port);                                    // 创建服务端的地址对象
            return ::connect(_sockfd, server.NetAddrPtr(), server.NetAddrLen()); // 连接远端服务器,返回0成功,-1失败
        }

        int Fd()
        {
            return _sockfd;
        }

        // 关闭套接字
        void Close() override
        {
            if (_sockfd >= 0) // 仅当套接字有效时才关闭,避免重复关闭
                ::close(_sockfd);
        }

    private:
        int _sockfd; // 套接字文件描述符
    };
}