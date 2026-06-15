#pragma once
#include <iostream>
#include <string>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// IPv4地址封装: 主机格式 <-> 网络格式
class InetAddr
{
public:
    // 构造: 网络地址->主机格式
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        _port = ntohs(_addr.sin_port); // port
        char ipbuffer[64];             // 出参
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(ipbuffer));
        _ip = ipbuffer; // ip
    }

    // 构造: 主机格式->网络地址
    InetAddr(const std::string &ip, uint16_t port)
        : _ip(ip), _port(port)
    {
        memset(&_addr, 0, sizeof(_addr));
        _addr.sin_family = AF_INET;
        inet_pton(AF_INET, _ip.c_str(), &_addr.sin_addr); // ip
        _addr.sin_port = htons(_port);                    // port
    }

    // 获取可读IP
    std::string Ip() { return _ip; }
    // 获取端口
    uint16_t Port() { return _port; }
    // 获取网络地址结构体
    const struct sockaddr_in &NetAddr() { return _addr; }
    // 获取ip:port字符串
    std::string StringAddr() { return _ip + ":" + std::to_string(_port); }

    // 比较地址是否相同
    bool operator==(const InetAddr &addr)
    {
        return addr._ip == _ip && addr._port == _port;
    }

    ~InetAddr() {}

private:
    struct sockaddr_in _addr; // 网络字节序地址结构
    std::string _ip;          // 点分十进制IP
    uint16_t _port;           // 主机字节序端口
};