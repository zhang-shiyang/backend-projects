#pragma once

#include <iostream>
#include <string>
#include <cstring>
#include <functional>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h> 
#include <arpa/inet.h>  
#include <netinet/in.h> 
#include <sys/wait.h>

// / 程序退出状态码枚举
enum ExitCode
{
    OK = 0,      // 正常退出
    USAGE_ERR,   // 参数错误
    SOCKET_ERR,  // 创建socket失败
    BIND_ERR,    // 绑定失败
    LISTEN_ERR,  // 监听失败
    CONNECT_ERR, // 连接服务器失败
    FORK_ERR,    // 创建进程失败
    OPEN_ERR     // 打开文件失败
};

// 禁止拷贝基类: 继承后无法拷贝/赋值
class NoCopy
{
public:
    NoCopy() {}
    ~NoCopy() {}

    NoCopy(const NoCopy &) = delete;                  
    NoCopy &operator=(const NoCopy &) = delete;
};

// 地址类型转换宏: sockaddr_in → sockaddr*
#define CONV(addr) ((struct sockaddr *)&addr)