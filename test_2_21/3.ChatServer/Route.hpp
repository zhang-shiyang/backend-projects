#pragma once

#include <iostream>
#include <string>
#include <cstring>
#include <vector>
#include "InetAddr.hpp"
#include "Log.hpp"
#include "Mutex.hpp"

using namespace LogModule;
using namespace MutexModule;

// 路由模块: UDP群聊转发
class Route
{
private:
    // 判断用户是否在线
    bool IsExist(InetAddr &peer)
    {
        for (auto &user : _online_user)
        {
            if (user == peer)
            {
                return true;
            }
        }
        return false;
    }

    // 添加在线用户
    void AddUser(InetAddr &peer)
    {
        LOG(LogLevel::INFO) << "新增在线用户: " << peer.StringAddr();
        _online_user.push_back(peer);
    }

    // 删除离线用户
    void DeleteUser(InetAddr &peer)
    {
        for (auto iter = _online_user.begin(); iter != _online_user.end(); iter++)
        {
            if (*iter == peer)
            {
                LOG(LogLevel::INFO) << "删除用户: " << peer.StringAddr();
                _online_user.erase(iter);
                break;
            }
        }
    }

public:
    Route()
    {
    }

    // 消息路由: 群发消息+上下线管理
    void MessageRoute(int sockfd, const std::string &message, InetAddr &peer)
    {
        LockGuard lockguard(_mutex);

        // 未入线则加入列表
        if (!IsExist(peer))
            AddUser(peer);

        // 构造转发消息
        std::string send_message = peer.StringAddr() + "# " + message;

        // 转发给所有在线用户
        for (auto &user : _online_user)
        {
            sendto(sockfd, send_message.c_str(), send_message.size(), 0,
                   (const struct sockaddr *)&(user.NetAddr()), sizeof(user.NetAddr()));
        }

        // 收到QUIT则下线
        if (message == "QUIT")
        {
            DeleteUser(peer);
        }
    }

    ~Route()
    {
    }

private:
    std::vector<InetAddr> _online_user; // 在线用户列表
    Mutex _mutex;                       // 互斥锁
};