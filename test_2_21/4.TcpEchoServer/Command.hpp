#pragma once

#include <iostream>
#include <string>
#include <cstdio>
#include <set>
#include "Command.hpp"
#include "InetAddr.hpp"
#include "Log.hpp"

using namespace LogModule;

// 命令执行类(带白名单校验)
class Command
{
public:
    // 构造: 初始化命令白名单
    Command()
    {
        _WhiteListCommands.insert("ls");
        _WhiteListCommands.insert("pwd");
        _WhiteListCommands.insert("ls -l");
        _WhiteListCommands.insert("touch haha.txt");
        _WhiteListCommands.insert("who");
        _WhiteListCommands.insert("whoami");
    }

    // 校验命令是否在白名单内
    bool IsSafeCommand(const std::string &cmd)
    {
        auto iter = _WhiteListCommands.find(cmd);
        return iter != _WhiteListCommands.end();
    }

    // 执行安全命令, 返回结果字符串
    std::string Execute(const std::string &cmd, InetAddr &addr)
    {
        // 1. 安全校验
        if (!IsSafeCommand(cmd))
        {
            return "非法命令! "; 
        }

        std::string client = addr.StringAddr(); // 客户端地址

        // 2. 执行命令
        FILE *fp = popen(cmd.c_str(), "r"); 
        if (!fp)
        {
            return std::string("命令执行失败: ") + cmd;
        }

        std::string res;
        char line[1024];
        while (fgets(line, sizeof(line), fp)) 
        {
            res += line;
        }
        pclose(fp); 

        std::string result = client + " execute done, result is: \n" + res;
        LOG(LogLevel::DEBUG) << result; 
        return result;
    }

    ~Command()
    {
    }

private:
    std::set<std::string> _WhiteListCommands; // 命令白名单
};