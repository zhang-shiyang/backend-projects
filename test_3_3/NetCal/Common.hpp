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
    OK = 0,
    USAGE_ERR, // 参数使用错误
    SOCKET_ERR,
    BIND_ERR,
    LISTEN_ERR,
    CONNECT_ERR,
    FORK_ERR,
    OPEN_ERR
};

// 继承后禁用拷贝和赋值
class NoCopy
{
public:
    NoCopy() {}
    ~NoCopy() {}
    NoCopy(const NoCopy &) = delete;
    const NoCopy &operator=(const NoCopy &) = delete;
};

// 地址强制类型转换为sockaddr*
#define CONV(addr) ((struct sockaddr *)&addr)