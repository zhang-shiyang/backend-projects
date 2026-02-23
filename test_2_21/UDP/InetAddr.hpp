#pragma once
#include <iostream>
#include <string>
#include <sys/types.h>
#include <sys/socket.h> // socket 操作
#include <arpa/inet.h>  // struct sockaddr: 通用地址结构体
#include <netinet/in.h> // struct sockaddr_in：IPv4 地址结构体

// 将IPv4网络地址从网络格式转为易读的主机格式
class InetAddr
{
public:
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        _port = ntohs(_addr.sin_port); // 端口转主机字节序
        _ip = inet_ntoa(_addr.sin_addr); // IP转点分十进制字符串
    }

    std::string IP() { return _ip; } // 获取主机格式IP
    uint16_t Port() { return _port; }  // 获取主机格式端口

    ~InetAddr(){}
private:
    struct sockaddr_in _addr; // 原始 IPv4 地址结构体
    std::string _ip; // 点分十进制 IP 字符串
    uint16_t _port; // 主机字节序端口
};