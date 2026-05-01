#include <iostream>
#include "Common.hpp"
#include "InetAddr.hpp"

// 打印程序使用帮助
void Usage(std::string proc)
{
    std::cerr << "Usage: " << proc << " server_ip server_port" << std::endl;
}

// ./tcpclient server_ip server_port
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }
    std::string serverip = argv[1];           // 提取服务器IP
    uint16_t serverport = std::stoi(argv[2]); // 转换服务器端口

    // 1. 创建通信socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        exit(SOCKET_ERR);
    }

    // 2. 连接目标服务器
    InetAddr serveraddr(serverip, serverport); // 封装服务器地址
    int n = connect(sockfd, serveraddr.NetAddrPtr(), serveraddr.NetAddrLen()); // 发起TCP连接
    if (n < 0)
    {
        std::cerr << "connect error" << std::endl;
        exit(CONNECT_ERR);
    }

      // 3. 循环收发数据
    while (true)
    {
        std::string line;
        std::cout << "Please Enter# ";
        std::getline(std::cin, line);  // 读取用户输入

        write(sockfd, line.c_str(), line.size()); // 发送数据到服务器

        char buffer[1024];
        ssize_t size = read(sockfd, buffer, sizeof(buffer) - 1); // 读取服务器响应
        if (size > 0)
        {
            buffer[size] = 0;
            std::cout << "server echo# " << buffer << std::endl; // 打印服务器响应
        }
    }

    close(sockfd); // 关闭通信socket
    return 0;
}