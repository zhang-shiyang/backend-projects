#include <iostream>
#include "Common.hpp"
#include "InetAddr.hpp"

// 打印帮助提示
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

    std::string serverip = argv[1];           
    uint16_t serverport = std::stoi(argv[2]); 

    // 1. 创建TCP客户端套接字
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        exit(SOCKET_ERR);
    }

    // 2. 封装服务器地址并发起连接
    InetAddr serveraddr(serverip, serverport); 
    int n = connect(sockfd, serveraddr.NetAddrPtr(), serveraddr.NetAddrLen());
    if (n < 0)
    {
        std::cerr << "connect error" << std::endl;
        exit(CONNECT_ERR);
    }

    // 3. 循环: 发送消息 + 接收回显
    while (true)
    {
        // 输入消息
        std::string line;
        std::cout << "Please Enter# ";
        std::getline(std::cin, line);  

        // 发送给服务端
        write(sockfd, line.c_str(), line.size()); 

        // 接收服务端响应
        char buffer[1024];
        ssize_t size = read(sockfd, buffer, sizeof(buffer) - 1); 
        if (size > 0)
        {
            buffer[size] = 0;
            std::cout << "server echo# " << buffer << std::endl; 
        }
    }

    // 关闭套接字
    close(sockfd); 
    return 0;
}