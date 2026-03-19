#pragma once
#include "Common.hpp"

class InetAddr
{
public:
    InetAddr() {}

    // 网络转本地
    InetAddr(struct sockaddr_in &addr)
        : _addr(addr)
    {
        // 网络端口转本地
        _port = ntohs(_addr.sin_port);
        // 网络IP转本地
        char ipbuffer[64];
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(ipbuffer));
        _ip = ipbuffer;
    }

    // 本地转网络
    InetAddr(const std::string &ip, uint16_t port)
        : _ip(ip), _port(port)
    {
        // 本地IP转网络
        memset(&_addr, 0, sizeof(_addr)); // 清空地址结构体
        _addr.sin_family = AF_INET;
        inet_pton(AF_INET, _ip.c_str(), &_addr.sin_addr);
        // 本地端口转网络
        _addr.sin_port = htons(_port);
    }

    // 任意IP绑定
    InetAddr(uint16_t port)
        : _port(port), _ip()
    {
        // IP设为本机所有网卡
        memset(&_addr, 0, sizeof(_addr));
        _addr.sin_family = AF_INET;
        _addr.sin_addr.s_addr = INADDR_ANY;

        // 本地端口转网络
        _addr.sin_port = htons(_port);
    }

    // 设置网络地址信息
    void SetAddr(struct sockaddr_in &addr)
    {
        _addr = addr;
        // 网络端口转本地
        _port = ntohs(_addr.sin_port);
        // 网络IP转本地
        char ipbuffer[64];
        inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(_addr));
        _ip = ipbuffer;
    }

    std::string Ip() { return _ip; }
    uint16_t Port() { return _port; }
    const struct sockaddr_in &NetAddr() { return _addr; }       // 获取网络地址
    const struct sockaddr *NetAddrPtr() { return CONV(_addr); } // 获取通用地址指针
    socklen_t NetAddrLen() { return sizeof(_addr); }            // 获取网络地址长度

    // 判断两个网络地址是否相同
    bool operator==(const InetAddr &addr)
    {
        return addr._ip == _ip && addr._port == _port;
    }

    // 将地址格式化为 ip:port 字符串
    std::string StringAddr()
    {
        return _ip + ":" + std::to_string(_port);
    }

    ~InetAddr() {}

private:
    struct sockaddr_in _addr; // IPv4网络地址
    std::string _ip;          // 本地IP
    uint16_t _port;           // 本地端口
};