#pragma once

#include <iostream>
#include <memory>
#include <unordered_map>

#include "Log.hpp"
#include "Epoller.hpp"
#include "Connection.hpp"

using namespace LogModule;

// Reactor 反应堆: 事件监听 + 分发 + 连接管理
class Reactor
{
    static const int revs_num = 128;

private:
    // 判断连接是否存在（内部）
    bool IsConnectionExistsHelper(int sockfd)
    {
        auto iter = _connections.find(sockfd);
        return iter != _connections.end();
    }

    // 判断连接是否存在（智能指针）
    bool IsConnectionExists(const std::shared_ptr<Connection> &conn)
    {
        return IsConnectionExistsHelper(conn->GetSockFd());
    }

    // 判断连接是否存在（sockfd）
    bool IsConnectionExists(int sockfd)
    {
        return IsConnectionExistsHelper(sockfd);
    }

    // 无连接
    bool IsConnectionEmpty()
    {
        return _connections.empty();
    }

    // 等待一次就绪事件
    int LoopOnce(int timeout)
    {
        return _epoller_ptr->WaitEvents(_revs, revs_num, timeout);
    }

    // 事件分发
    void Dispatcher(int n)
    {
        for (int i = 0; i < n; i++)
        {
            int sockfd = _revs[i].data.fd;
            uint32_t revents = _revs[i].events;

            // 异常事件统一当读写处理
            if (revents & EPOLLERR)
                revents |= (EPOLLIN | EPOLLOUT);
            if (revents & EPOLLHUP)
                revents |= (EPOLLIN | EPOLLOUT);

            // 读事件
            if (revents & EPOLLIN && IsConnectionExists(sockfd))
                _connections[sockfd]->Recver();

            // 写事件
            if (revents & EPOLLOUT && IsConnectionExists(sockfd))
                _connections[sockfd]->Sender();
        }
    }

public:
    Reactor()
        : _epoller_ptr(std::make_unique<Epoller>()),
          _isrunning(false)
    {
    }

    // 主循环
    void Loop()
    {
        if (IsConnectionEmpty())
            return;

        _isrunning = true;
        int timeout = -1; // 永久非阻塞
        while (_isrunning)
        {
            PrintConnection();
            int n = LoopOnce(timeout);
            Dispatcher(n);
        }
        _isrunning = false;
    }

    // 添加连接: 加入 epoll + 加入 map
    void AddConnection(std::shared_ptr<Connection> &conn)
    {
        if (IsConnectionExists(conn))
        {
            LOG(LogLevel::WARNING) << "conn exists: " << conn->GetSockFd();
            return;
        }

        // 加入 epoll
        uint32_t events = conn->GetEvent();
        int sockfd = conn->GetSockFd();
        _epoller_ptr->AddEvent(sockfd, events);

        // 设置所属 Reactor
        conn->SetOwner(this);

        // 加入管理 map
        _connections[sockfd] = conn;
    }

    // 动态开关读写事件
    void EnableReadWrite(int sockfd, bool enableread, bool enablewrite)
    {
        if (!IsConnectionExists(sockfd))
        {
            LOG(LogLevel::WARNING) << "EnableReadWrite: conn not exists: " << sockfd;
            return;
        }

        // 设置 ET + 读写事件
        uint32_t new_event = EPOLLET;
        if(enableread)
            new_event |= EPOLLIN;
        if(enablewrite)
            new_event |= EPOLLOUT;

        _connections[sockfd]->SetEvent(new_event);
        _epoller_ptr->ModEvent(sockfd, new_event);
    }

    // 删除连接: 从epoll移除 + 关闭fd
    void DelConnection(int sockfd)
    {
        _epoller_ptr->DelEvent(sockfd);
        _connections.erase(sockfd);
        close(sockfd);
        LOG(LogLevel::INFO) << "client quit: " << sockfd;
    }

    // 停止反应堆
    void Stop()
    {
        _isrunning = false;
    }

    // 打印当前管理的fd
    void   PrintConnection()
    {
        std::cout << "当前 Reactor 管理 fd: ";
        for (auto &conn : _connections)
        {
            std::cout << conn.second->GetSockFd() << " ";
        }
        std::cout << "\r\n";
    }

    ~Reactor()
    {
    }

private:
    std::unique_ptr<Epoller> _epoller_ptr;                             // epoll模型
    bool _isrunning;                                                   // 运行状态
    std::unordered_map<int, std::shared_ptr<Connection>> _connections; // 连接管理
    struct epoll_event _revs[revs_num];                                // 就绪事件数组
};