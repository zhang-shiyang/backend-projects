#pragma once

#include <iostream>
#include <string>
#include <functional>
#include "InetAddr.hpp"

class Reactor;

// 业务回调函数类型: 处理客户端消息
using handler_t = std::function<std::string(std::string &)>;

// 连接基类: 封装 fd + 事件 + 回调
class Connection
{
public:
    Connection()
        : _events(0),
          _owner(nullptr)
    {
    }

    // 设置监听事件
    void SetEvent(const uint32_t &events)
    {
        _events = events;
    }

    // 获取监听事件
    uint32_t GetEvent()
    {
        return _events;
    }

    // 设置所属 Reactor
    void SetOwner(Reactor *owner)
    {
        _owner = owner;
    }

    // 获取所属 Reactor
    Reactor *GetOwner()
    {
        return _owner;
    }

    // 注册业务回调
    void RegisterHandler(handler_t handler)
    {
        _handler = handler;
    }

    // 纯虚函数: 子类必须实现
    virtual void Recver() = 0;   // 读事件处理
    virtual void Sender() = 0;   // 写事件处理
    virtual void Excepter() = 0; // 异常处理
    virtual int GetSockFd() = 0; // 获取套接字

    ~Connection()
    {
    }

public:
    handler_t _handler; // 业务回调函数

private:
    uint32_t _events; // 监听的事件类型
    Reactor *_owner;  // 所属反应堆
};