#pragma once
#include "Common.hpp"

// IPv4地址转换封装类
class InetAddr
{
public:
    InetAddr() {}

    // 网络→主机
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        _port = ntohs(_addr.sin_port); // 网络端口转主机
        char ipbuffer[64];
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(ipbuffer)); // 网络IP转点分十进制
        _ip = ipbuffer;
    }

    // 主机→网络
    InetAddr(const std::string &ip, uint16_t port)
        : _ip(ip), _port(port)
    {
        memset(&_addr, 0, sizeof(_addr));
        _addr.sin_family = AF_INET;                       // 设置IPv4协议族
        inet_pton(AF_INET, _ip.c_str(), &_addr.sin_addr); // 本地IP转网络
        _addr.sin_port = htons(_port);                    // 本地端口转网络
    }

    // 任意IP绑定
    InetAddr(uint16_t port)
        : _port(port), _ip()
    {
        memset(&_addr, 0, sizeof(_addr));
        _addr.sin_family = AF_INET;
        _addr.sin_addr.s_addr = INADDR_ANY; // 绑定所有网卡
        _addr.sin_port = htons(_port);      // 本地端口转网络
    }

    // 设置网络地址信息
    void SetAddr(struct sockaddr_in &addr)
    {
        _addr = addr;
        _port = ntohs(_addr.sin_port); // 网络端口转主机
        char ipbuffer[64];
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(_addr)); // 网络IP转点分十进制
        _ip = ipbuffer;
    }

    // 获取主机IP
    std::string Ip() { return _ip; }
    // 获取主机端口
    uint16_t Port() { return _port; }
    // 获取网络地址
    const struct sockaddr_in &NetAddr() { return _addr; }
    // 通用地址指针
    const struct sockaddr *NetAddrPtr() { return CONV(_addr); }
    // 地址结构体长度
    socklen_t NetAddrLen() { return sizeof(_addr); }

    // 重载==：比较地址是否相同
    bool operator==(const InetAddr &addr)
    {
        return addr._ip == _ip && addr._port == _port;
    }

    // 地址转字符串(ip:port)
    std::string StringAddr()
    {
        return _ip + ":" + std::to_string(_port);
    }

    ~InetAddr() {}

private:
    struct sockaddr_in _addr; // IPv4网络地址结构体
    std::string _ip;          // 主机IP(点分十进制)
    uint16_t _port;           // 主机端口
};