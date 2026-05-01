#pragma once
#include "Common.hpp"
#include "Log.hpp"
#include "InetAddr.hpp"
#include "ThreadPool.hpp"

using namespace LogModule;
using namespace ThreadPoolModule;

using func_t = std::function<std::string(const std::string &, InetAddr &)>; // 函数类型

const static int defaultsockfd = -1; // 默认无效socketfd
const static int backlog = 8;        // listen最大挂起连接数

class TcpServer : public NoCopy // TCP服务器类(禁止拷贝)
{
public:
    // 初始化端口+回调函数
    TcpServer(uint16_t port, func_t func)
        : _port(port),
          _listensockfd(defaultsockfd),
          _isrunning(false),
          _func(func)
    {
    }

    // 初始化服务器
    void Init()
    {
        // 1. 创建套接字
        _listensockfd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET=IPv4, SOCK_STREAM=TCP
        if (_listensockfd < 0)
        {
            LOG(LogLevel::FATAL) << "socket error";
            exit(SOCKET_ERR);
        }

        LOG(LogLevel::INFO) << "socket success: " << _listensockfd;

        // 2. 绑定端口
        InetAddr local(_port); // 创建本地地址对象
        int n = bind(_listensockfd, local.NetAddrPtr(), local.NetAddrLen());
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "bind error";
            exit(BIND_ERR);
        }
        LOG(LogLevel::INFO) << "bind success: " << _listensockfd;

        // 3. 监听端口
        n = listen(_listensockfd, backlog); // backlog=最大挂起连接数
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "listen error";
            exit(LISTEN_ERR);
        }
        LOG(LogLevel::INFO) << "listen success: " << _listensockfd;
    }

    // 线程数据封装类
    class ThreadData
    {
    public:
        // 初始化socket/地址/服务器对象
        ThreadData(int fd, InetAddr &ar, TcpServer *s)
            : sockfd(fd),
              addr(ar),
              tsvr(s)
        {
        }

    public:
        int sockfd;      // 通信socketfd
        InetAddr addr;   // 客户端地址
        TcpServer *tsvr; // 服务器指针
    };

    // 处理客户端请求
    void Service(int sockfd, InetAddr &peer)
    {
        char buffer[1024];
        while (true)
        {
            // 读取客户端数据
            ssize_t n = read(sockfd, buffer, sizeof(buffer) - 1); // 留1字节存'\0'
            if (n > 0)                                            // 读取成功
            {
                buffer[n] = 0; // 字符串结尾
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " #" << buffer;

                std::string echo_string = _func(buffer, peer); // 执行回调处理

                // 回写处理结果
                write(sockfd, echo_string.c_str(), echo_string.size());
            }
            else if (n == 0) // 客户端关闭连接
            {
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " 退出了...";
                close(sockfd); // 关闭通信socket
                break;
            }
            else // 读取异常
            {
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " 异常...";
                close(sockfd); // 关闭通信socket
                break;
            }
        }
    }

    // 线程入口函数(静态)
    static void *Routine(void *args)
    {
        pthread_detach(pthread_self());                   // 设置线程分离态
        ThreadData *td = static_cast<ThreadData *>(args); // 转换数据对象
        td->tsvr->Service(td->sockfd, td->addr);          // 处理客户端请求
        delete td;                                        // 释放数据对象
        return nullptr;
    }

    // 运行服务器
    void Run()
    {
        _isrunning = true; // 标记服务器运行
        while (_isrunning)
        {
            // 接受客户端连接
            struct sockaddr_in peer;
            socklen_t len = sizeof(sockaddr_in);
            int sockfd = accept(_listensockfd, CONV(peer), &len); // 阻塞等待连接
            if (sockfd < 0)
            {
                LOG(LogLevel::WARNING) << "accept error";
                continue;
            }
            InetAddr addr(peer); // 转换为客户端地址对象
            LOG(LogLevel::INFO) << "accept success, peer addr: " << addr.StringAddr();

            // version0: 单进程
            // Service(sockfd, addr);

            // version1: 多线程版本
            ThreadData *td = new ThreadData(sockfd, addr, this); // 创建线程数据
            pthread_t tid;
            pthread_create(&tid, nullptr, Routine, td); // 创建处理线程

            // version2: 多进程版本(双fork创建孤儿进程，避免僵尸进程)
            // pid_t id = fork();
            // if (id < 0) // fork失败
            // {
            //     LOG(LogLevel::FATAL) << "fork error";
            //     exit(FORK_ERR);
            // }
            // else if (id == 0) // 子进程
            // {
            //     close(_listensockfd); // 子进程关闭监听fd，避免资源竞争
            //     if (fork() > 0)       // 再次fork，创建孙子进程
            //         exit(OK);         // 子进程退出，孙子进程变为孤儿进程（由init接管）

            //     Service(sockfd, addr); // 孙子进程处理客户端请求
            //     exit(OK);
            // }
            // else // 父进程
            // {
            //     close(sockfd); // 父进程关闭通信fd，仅保留监听fd

            //     // 等待子进程退出，避免子进程变成僵尸进程
            //     pid_t rid = waitpid(id, nullptr, 0);
            // }

            // version3: 线程池版本: 线程池一般比较适合处理短服务
            // ThreadPool<task_t>::GetInstance()->Enqueue([this, sockfd, &addr]() 
            // { 
            //     // 捕获sockfd和addr值（避免引用失效），处理客户端请求
            //     this->Service(sockfd, addr);
            //     close(sockfd); // 处理完成后关闭通信fd
            // });
        }

        _isrunning = false; // 标记服务器停止
    }

    ~TcpServer()
    {
    }

private:
    uint16_t _port;    // 服务器端口
    int _listensockfd; // 监听socketfd
    bool _isrunning;   // 服务器运行状态
    func_t _func;      // 业务回调函数
};