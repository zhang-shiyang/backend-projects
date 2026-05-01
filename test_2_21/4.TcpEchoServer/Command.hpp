#pragma once

#include <iostream>
#include <string>
#include <cstdio>
#include <set>
#include "Command.hpp"
#include "InetAddr.hpp"
#include "Log.hpp"

using namespace LogModule;

class Command
{
public:
    // 初始化命令白名单
    Command()
    {
        _WhiteListCommands.insert("ls");
        _WhiteListCommands.insert("pwd");
        _WhiteListCommands.insert("ls -l");
        _WhiteListCommands.insert("touch haha.txt");
        _WhiteListCommands.insert("who");
        _WhiteListCommands.insert("whoami");
    }

    // 校验命令是否安全
    bool IsSafeCommand(const std::string &cmd)
    {
        auto iter = _WhiteListCommands.find(cmd);
        return iter != _WhiteListCommands.end();
    }

    // 执行安全命令并返回结果
    std::string Execute(const std::string &cmd, InetAddr &addr)
    {
        // 1. 校验白名单
        if (!IsSafeCommand(cmd))
        {
            return std::string("坏人"); // 非安全命令直接返回
        }

        std::string who = addr.StringAddr(); // 获取客户端地址

        // 2. 执行系统命令
        FILE *fp = popen(cmd.c_str(), "r"); // 打开命令管道
        if (nullptr == fp)
        {
            return std::string("你要执行的命令不存在: ") + cmd;
        }
        std::string res;
        char line[1024];
        while (fgets(line, sizeof(line), fp)) // 读取命令输出
        {
            res += line;
        }
        pclose(fp); // 关闭管道
        std::string result = who + "execute done, result is: \n" + res;
        LOG(LogLevel::DEBUG) << result; // 记录执行日志
        return result;
    }

    ~Command()
    {
    }

private:
    std::set<std::string> _WhiteListCommands; // 命令白名单集合
};