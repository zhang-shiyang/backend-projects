#pragma once
#include <iostream>
#include <string>
#include <cstring>
#include <functional>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h> // socket 操作
#include <arpa/inet.h>  // 通用地址结构体
#include <netinet/in.h> // IPv4地址结构体
#include <sys/wait.h>

// / 程序退出状态码枚举
enum ExitCode
{
    OK = 0,      // 正常退出
    USAGE_ERR,   // 参数使用错误
    SOCKET_ERR,  // 创建socket错误
    BIND_ERR,    // 绑定地址错误
    LISTEN_ERR,  // 监听端口错误
    CONNECT_ERR, // 连接服务器错误
    FORK_ERR     // 创建子进程错误
};

// 禁止拷贝基类（继承后禁用拷贝赋值）
class NoCopy
{
public:
    NoCopy() {}
    ~NoCopy() {}
    NoCopy(const NoCopy &) = delete;                  // 禁用拷贝构造
    const NoCopy &operator=(const NoCopy &) = delete; // 禁用赋值重载
};

// 地址类型强制转换（sockaddr_in→sockaddr*）
#define CONV(addr) ((struct sockaddr *)&addr)