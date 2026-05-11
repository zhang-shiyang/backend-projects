#pragma once

#include <iostream>
#include <unistd.h>
#include <sys/epoll.h>
#include "Log.hpp"
#include "Common.hpp"

using namespace LogModule;

// Epoll 封装类: 统一管理创建、增删改事件、等待
class Epoller
{
public:
    // 构造: 创建 epoll 实例
    Epoller() : _epfd(-1)
    {
        _epfd = epoll_create(128);
        if (_epfd < 0)
        {
            LOG(LogLevel::FATAL) << "epoll_create error!!!";
            exit(EPOLL_CREATE_ERR);
        }
        LOG(LogLevel::INFO) << "epoll_create success: " << _epfd;
    }

    // 事件操作辅助函数: 增/删/改
    void ModEventHelper(int sockfd, uint32_t events, int oper)
    {
        struct epoll_event ev;
        ev.events = events;
        ev.data.fd = sockfd;

        int n = epoll_ctl(_epfd, oper, sockfd, &ev);
        if (n < 0)
        {
            LOG(LogLevel::ERROR) << "epoll_ctl error";
            return;
        }
        LOG(LogLevel::INFO) << "epoll_ctl success: " << sockfd;
    }

    // 添加事件
    void AddEvent(int sockfd, uint32_t events)
    {
        ModEventHelper(sockfd, events, EPOLL_CTL_ADD);
    }

    // 删除事件
    void DelEvent(int sockfd)
    {
        int n = epoll_ctl(sockfd, EPOLL_CTL_DEL, sockfd, nullptr);
    }

    // 修改事件
    void ModEvent(int sockfd, uint32_t events)
    {
        ModEventHelper(sockfd, events, EPOLL_CTL_MOD);
    }

    // 等待事件就绪
    int WaitEvents(struct epoll_event revs[], int maxnum, int timeout)
    {
        int n = epoll_wait(_epfd, revs, maxnum, timeout);
        if (n < 0)
            LOG(LogLevel::WARNING) << "epoll_wait error";
        else if (n == 0)
            LOG(LogLevel::WARNING) << "epoll_wait timeout";

        return n;
    }

    // 析构：关闭 epoll fd
    ~Epoller()
    {
        if (_epfd >= 0)
            close(_epfd);
    }

private:
    int _epfd; // epoll 文件描述符
};
