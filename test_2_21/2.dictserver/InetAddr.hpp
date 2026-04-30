#pragma once

#include <iostream>
#include <string>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// IPv4地址转换工具: 网络字节序 <-> 主机可读格式
class InetAddr
{
public:
    // 构造: 传入网络地址, 自动解析IP和端口
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        _port = ntohs(_addr.sin_port);   // 端口: 网络序转主机序
        _ip = inet_ntoa(_addr.sin_addr); // IP: 网络格式转点分十进制
    }

    // 获取可读IP
    std::string Ip()
    {
        return _ip;
    }

    // 获取主机序端口
    uint16_t Port()
    {
        return _port;
    }

    ~InetAddr() {}

private:
    struct sockaddr_in _addr; // 原生IPv4地址结构
    std::string _ip;          // 点分十进制IP
    uint16_t _port;           // 主机字节序端口
};