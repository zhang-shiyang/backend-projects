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
    // 网络转主机
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        _port = ntohs(_addr.sin_port); // 端口转主机字节序
        //_ip = inet_ntoa(_addr.sin_addr); // IP转点分十进制字符串
        char ipbuffer[64];
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(ipbuffer));
        _ip = ipbuffer;
    }

    // 主机转网络
    InetAddr(const std::string &ip, uint16_t port)
        : _ip(ip), _port(port)
    {
        memset(&_addr, 0, sizeof(_addr));
        _addr.sin_family = AF_INET;
        inet_pton(AF_INET, _ip.c_str(), &_addr.sin_addr);
        _addr.sin_port = htons(_port);
    }

    std::string Ip() { return _ip; } // 获取主机格式IP

    uint16_t Port() { return _port; } // 获取主机格式端口

    const struct sockaddr_in &NetAddr() { return _addr; }

    bool operator==(const InetAddr &addr)
    {
        return addr._ip == _ip && addr._port == _port;
    }

    std::string StringAddr()
    {
        return _ip + ":" + std::to_string(_port);
    }

    ~InetAddr() {}

private:
    struct sockaddr_in _addr; // 原始 IPv4 地址结构体
    std::string _ip;          // 点分十进制IP
    uint16_t _port;           // 主机字节序端口
};