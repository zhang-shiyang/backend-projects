#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// ./udpclient server_ip server_port
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: " << argv[0] << " server_ip server_port" << std::endl;
        return 1;
    }
    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);

    // 1. 创建socket
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        return 2;
    }

    // 2. 填写服务器信息（无需bind，OS自动分配端口）
    struct sockaddr_in server;                             // 定义服务器地址结构体
    memset(&server, 0, sizeof(server));                    // 清空结构体
    server.sin_family = AF_INET;                           // 指定IPv4地址族
    server.sin_port = htons(server_port);                  // 端口转网络字节序
    server.sin_addr.s_addr = inet_addr(server_ip.c_str()); // IP转网络字节序二进制值

    // 3. 循环收发消息
    while (true)
    {
        std::string input;
        std::cout << "Please Enter# ";
        std::getline(std::cin, input);

        // 发送消息至服务器
        int n = sendto(sockfd, input.c_str(), input.size(), 0, (struct sockaddr *)&server, sizeof(server));

        // 接收服务器回包
        char buffer[1024];
        struct sockaddr_in peer; // 服务器地址结构体
        socklen_t len = sizeof(buffer) - 1;
        int m = recvfrom(sockfd, buffer, len, 0, (struct sockaddr *)&peer, &len);
        if (m > 0)
        {
            buffer[m] = 0;
            std::cout << buffer << std::endl;
        }
    }

    return 0;
}