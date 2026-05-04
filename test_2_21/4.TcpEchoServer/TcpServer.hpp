#pragma once
#include "Common.hpp"
#include "Log.hpp"
#include "InetAddr.hpp"
#include "ThreadPool.hpp"

using namespace LogModule;
using namespace ThreadPoolModule;

// 业务回调函数: 处理客户端信息
using func_t = std::function<std::string(const std::string &, InetAddr &)>;

//线程池任务类型: 无参无返回值
using task_t = std::function<void()>;

const static int defaultsockfd = -1;
const static int backlog = 8;

// TCP服务器(禁止拷贝)
class TcpServer : public NoCopy
{
public:
    // 构造: 初始化端口 + 业务回调
    TcpServer(uint16_t port, func_t func)
        : _port(port),
          _listensockfd(defaultsockfd),
          _isrunning(false),
          _func(func)
    {
    }

    // 初始化服务器: 创建socket + 绑定 + 监听
    void Init()
    {
        // 1. 创建TCP套接字
        _listensockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (_listensockfd < 0)
        {
            LOG(LogLevel::FATAL) << "socket error";
            exit(SOCKET_ERR);
        }

        LOG(LogLevel::INFO) << "socket success: " << _listensockfd;

        // 2. 绑定端口
        InetAddr local(_port);
        int n = bind(_listensockfd, local.NetAddrPtr(), local.NetAddrLen());
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "bind error";
            exit(BIND_ERR);
        }
        LOG(LogLevel::INFO) << "bind success: " << _listensockfd;

        // 3. 监听端口
        n = listen(_listensockfd, backlog);
        if (n < 0)
        {
            LOG(LogLevel::FATAL) << "listen error";
            exit(LISTEN_ERR);
        }
        LOG(LogLevel::INFO) << "listen success: " << _listensockfd;
    }

    // 线程数据封装：传递给工作线程
    class ThreadData
    {
    public:
        ThreadData(int fd, InetAddr &ar, TcpServer *s)
            : sockfd(fd),
              addr(ar),
              tsvr(s)
        {
        }

    public:
        int sockfd;      // 通信套接字
        InetAddr addr;   // 客户端地址
        TcpServer *tsvr; // 服务器对象指针
    };

    // 服务处理：读取消息 -> 回调处理 -> 回发响应
    void Service(int sockfd, InetAddr &peer)
    {
        char buffer[1024];
        while (true)
        {
            // 1. 读取客户端数据
            ssize_t n = read(sockfd, buffer, sizeof(buffer) - 1);
            if (n > 0)
            {
                buffer[n] = 0;
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " #" << buffer;

                // 2. 执行业务回调
                std::string echo_str = _func(buffer, peer);

                // 3. 回写响应
                write(sockfd, echo_str.c_str(), echo_str.size());
            }
            else if (n == 0) // 客户端断开
            {
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " 退出了...";
                close(sockfd);
                break;
            }
            else // 读取异常
            {
                LOG(LogLevel::DEBUG) << peer.StringAddr() << " 读取异常...";
                close(sockfd);
                break;
            }
        }
    }

    // 线程入口函数(分离线程)
    static void *Routine(void *args)
    {
        pthread_detach(pthread_self());
        ThreadData *td = static_cast<ThreadData *>(args);
        td->tsvr->Service(td->sockfd, td->addr);
        delete td;
        return nullptr;
    }

    // 运行服务器: 循环accept -> 创建线程处理
    void Run()
    {
        _isrunning = true;
        while (_isrunning)
        {
            // 1. 阻塞等待客户端连接
            struct sockaddr_in peer;
            socklen_t len = sizeof(peer);
            int sockfd = accept(_listensockfd, CONV(peer), &len);

            if (sockfd < 0)
            {
                LOG(LogLevel::WARNING) << "accept error";
                continue;
            }

            InetAddr addr(peer); // 客户端地址
            LOG(LogLevel::INFO) << "accept success, peer addr: " << addr.StringAddr();

            // version1: 多线程版本
            // 创建线程处理新连接
            // ThreadData *td = new ThreadData(sockfd, addr, this);
            // pthread_t tid;
            // pthread_create(&tid, nullptr, Routine, td);

            // version2: 多进程版本(双fork创建孤儿进程，避免僵尸进程)
            // pid_t id = fork();
            // if (id < 0)
            // {
            //     LOG(LogLevel::FATAL) << "fork error";
            //     exit(FORK_ERR);
            // }
            // else if (id == 0)
            // {
            //     // 子进程
            //     close(_listensockfd);

            //     // 再次fork, 生成孙子进程
            //     if (fork() > 0)
            //         exit(OK); // 子进程退出，孙子进程变为孤儿进程（由init接管）

            //     // 孙子进程: 真正处理客户端请求
            //     Service(sockfd, addr);
            //     exit(OK);
            // }
            // else
            // {
            //     // 父进程: 只负责监听+accept，不处理业务
            //     close(sockfd);                       // 关闭通信fd
            //     pid_t rid = waitpid(id, nullptr, 0); // 等待子进程退出，防止僵尸进程
            // }

            // version3: 线程池版本(适合短服务/高并发)
            ThreadPool<task_t>::GetInstance()->Enqueue([this, sockfd, &addr]()
            {              
                // 让线程池处理客户端请求                                       
                this->Service(sockfd, addr);

                // 任务处理完毕, 关闭文件描述符
                close(sockfd); 
            });
        }
        _isrunning = false; 
    }

    ~TcpServer()
    {
    }

private:
    uint16_t _port;    // 服务器端口
    int _listensockfd; // 监听套接字
    bool _isrunning;   // 运行状态
    func_t _func;      // 业务处理回调
};


