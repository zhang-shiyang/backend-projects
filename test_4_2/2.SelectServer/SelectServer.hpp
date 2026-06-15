// #include <iostream>
// #include <memory>
// #include "Socket.hpp"

// using namespace SocketModule;

// // Select 多路复用 TCP 服务器
// class SelectServer
// {
//     // 最大支持描述符数量
//     const static int size = sizeof(fd_set) * 8;
//     const static int defaultfd = -1;

// public:
//     // 构造：初始化监听 socket
//     SelectServer(int port)
//         : _listensock(std::make_unique<TcpSocket>()),
//           _isrunning(false)
//     {
//         _listensock->BuildTcpSocketMethod(port);
//         // 清空 fd 数组
//         for (int i = 0; i < size; i++)
//         {
//             _fd_array[i] = defaultfd;
//         }

//         // 放入监听描述符
//         _fd_array[0] = _listensock->Fd();
//     }

//     // 启动服务器
//     void Start()
//     {
//         _isrunning = true;
//         while (_isrunning)
//         {
//             fd_set rfds;
//             FD_ZERO(&rfds);
//             int maxfd = defaultfd;

//             // 遍历数组，构建读集合
//             for (int i = 0; i < size; i++)
//             {
//                 if (_fd_array[i] == defaultfd)
//                     continue;

//                 FD_SET(_fd_array[i], &rfds);
//                 if (maxfd < _fd_array[i])
//                     maxfd = _fd_array[i];
//             }

//             PrintFd();
//             // 阻塞等待事件
//             int n = select(maxfd + 1, &rfds, nullptr, nullptr, nullptr);

//             // 处理 select 返回结果
//             switch (n)
//             {
//             case -1:
//                 LOG(LogLevel::ERROR) << "select error";
//                 break;
//             case 0:
//                 LOG(LogLevel::INFO) << "time out...";
//                 break;
//             default:
//                 LOG(LogLevel::DEBUG) << "有事件就绪了..., n: " << n;
//                 Dispatcher(rfds);
//                 break;
//             }
//         }
//         _isrunning = false;
//     }

//     // 事件分发器
//     void Dispatcher(fd_set &rfds)
//     {
//         for (int i = 0; i < size; i++)
//         {
//             if (_fd_array[i] == defaultfd)
//                 continue;

//             // 判断描述符是否就绪
//             if (FD_ISSET(_fd_array[i], &rfds))
//             {
//                 if (_fd_array[i] == _listensock->Fd())
//                     Accepter(); // 新连接
//                 else
//                     Recver(_fd_array[i], i); // 读数据
//             }
//         }
//     }

//     // 接受新连接
//     void Accepter()
//     {
//         InetAddr client;
//         std::shared_ptr<Socket> new_conn = _listensock->Accept(&client);
//         if (!new_conn)
//             return;

//         int sockfd = new_conn->Fd();
//         LOG(LogLevel::INFO) << "get a new link, sockfd: "
//                             << sockfd << ", client is: " << client.StringAddr();

//         // 找空位存入新 fd
//         int pos = 0;
//         for (; pos < size; pos++)
//         {
//             if (_fd_array[pos] == defaultfd)
//                 break;
//         }

//         if (pos == size)
//         {
//             LOG(LogLevel::WARNING) << "select server full";
//             close(sockfd);
//         }
//         else
//         {
//             _fd_array[pos] = sockfd;
//         }
//     }

//     // 读取客户端数据
//     void Recver(int fd, int pos)
//     {
//         char buffer[1024];
//         ssize_t n = recv(fd, buffer, sizeof(buffer) - 1, 0);
//         if (n > 0)
//         {
//             buffer[n] = 0;
//             std::cout << "client say@ " << buffer << std::endl;
//         }
//         else if (n <= 0)
//         {
//             // 客户端断开, 清理资源
//             close(fd);
//             _fd_array[pos] = defaultfd;
//             LOG(LogLevel::INFO) << "client quit, fd: " << fd;
//         }
//     }

//     // 打印当前 fd 列表
//     void PrintFd()
//     {
//         std::cout << "_fd_array[]: ";
//         for (int i = 0; i < size; i++)
//         {
//             if (_fd_array[i] == defaultfd)
//                 continue;
//             std::cout << _fd_array[i] << " ";
//         }
//         std::cout << "\r\n";
//     }

//     // 停止服务
//     void Stop()
//     {
//         _isrunning = false;
//     }

//     ~SelectServer() {}

// private:
//     std::unique_ptr<Socket> _listensock; // 监听套接字
//     bool _isrunning;                     // 运行状态
//     int _fd_array[size];                 // 管理所有连接 fd
// };


#pragma once

#include <iostream>
#include <memory>
#include <functional>   // + 加这个
#include "Socket.hpp"

using namespace SocketModule;

// Select 多路复用 TCP 服务器
class SelectServer
{
    const static int size = sizeof(fd_set) * 8;
    const static int defaultfd = -1;

public:
    // 定义回调类型
    using Handler = std::function<std::string(const std::string&, InetAddr&)>;

    // 支持端口+回调的构造函数
    SelectServer(int port, Handler handler)
        : _listensock(std::make_unique<TcpSocket>()),
          _isrunning(false),
          _handler(handler)
    {
        _listensock->BuildTcpSocketMethod(port);
        for (int i = 0; i < size; i++)
        {
            _fd_array[i] = defaultfd;
        }
        _fd_array[0] = _listensock->Fd();
    }

    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            fd_set rfds;
            FD_ZERO(&rfds);
            int maxfd = defaultfd;

            for (int i = 0; i < size; i++)
            {
                if (_fd_array[i] == defaultfd) continue;
                FD_SET(_fd_array[i], &rfds);
                if (maxfd < _fd_array[i]) maxfd = _fd_array[i];
            }

            PrintFd();
            int n = select(maxfd + 1, &rfds, nullptr, nullptr, nullptr);

            switch (n)
            {
            case -1:
                LOG(LogLevel::ERROR) << "select error";
                break;
            case 0:
                LOG(LogLevel::INFO) << "time out...";
                break;
            default:
                Dispatcher(rfds);
                break;
            }
        }
    }

    void Dispatcher(fd_set &rfds)
    {
        for (int i = 0; i < size; i++)
        {
            if (_fd_array[i] == defaultfd) continue;
            if (FD_ISSET(_fd_array[i], &rfds))
            {
                if (_fd_array[i] == _listensock->Fd())
                    Accepter();
                else
                    Recver(_fd_array[i], i);
            }
        }
    }

    void Accepter()
    {
        InetAddr client;
        std::shared_ptr<Socket> new_conn = _listensock->Accept(&client);
        if (!new_conn) return;

        int sockfd = new_conn->Fd();
        LOG(LogLevel::INFO) << "get a new link, sockfd: " << sockfd;

        int pos = 0;
        for (; pos < size; pos++)
        {
            if (_fd_array[pos] == defaultfd) break;
        }

        if (pos == size)
        {
            close(sockfd);
        }
        else
        {
            _fd_array[pos] = sockfd;
        }
    }

    void Recver(int fd, int pos)
    {
        char buffer[1024];
        ssize_t n = recv(fd, buffer, sizeof(buffer)-1, 0);
        if (n > 0)
        {
            buffer[n] = 0;
            std::string msg = buffer;

            // 调用回调
            InetAddr addr;
            std::string resp = _handler(msg, addr);

            // 回复
            send(fd, resp.c_str(), resp.size(), 0);
        }
        else if (n <= 0)
        {
            close(fd);
            _fd_array[pos] = defaultfd;
            LOG(LogLevel::INFO) << "client quit, fd: " << fd;
        }
    }

    void PrintFd()
    {
        std::cout << "_fd_array[]: ";
        for (int i = 0; i < size; i++)
        {
            if (_fd_array[i] == defaultfd) continue;
            std::cout << _fd_array[i] << " ";
        }
        std::cout << "\n";
    }

    void Stop() { _isrunning = false; }
    ~SelectServer() = default;

private:
    std::unique_ptr<Socket> _listensock;
    bool _isrunning;
    int _fd_array[size];

    Handler _handler;  // 回调对象
};