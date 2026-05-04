// #include <iostream>
// #include "Common.hpp"
// #include "InetAddr.hpp"

// // 打印帮助提示
// void Usage(std::string proc)
// {
//     std::cerr << "Usage: " << proc << " server_ip server_port" << std::endl;
// }

// // ./tcpclient server_ip server_port
// int main(int argc, char *argv[])
// {
//     if (argc != 3)
//     {
//         Usage(argv[0]);
//         exit(USAGE_ERR);
//     }

//     std::string serverip = argv[1];
//     uint16_t serverport = std::stoi(argv[2]);

//     // 1. 创建TCP客户端套接字
//     int sockfd = socket(AF_INET, SOCK_STREAM, 0);
//     if (sockfd < 0)
//     {
//         std::cerr << "socket error" << std::endl;
//         exit(SOCKET_ERR);
//     }

//     // 2. 封装服务器地址并发起连接
//     InetAddr serveraddr(serverip, serverport);
//     int n = connect(sockfd, serveraddr.NetAddrPtr(), serveraddr.NetAddrLen());
//     if (n < 0)
//     {
//         std::cerr << "connect error" << std::endl;
//         exit(CONNECT_ERR);
//     }

//     // 3. 循环: 发送消息 + 接收回显
//     while (true)
//     {
//         // 输入消息
//         std::string line;
//         std::cout << "Please Enter# ";
//         std::getline(std::cin, line);

//         // 发送给服务端
//         write(sockfd, line.c_str(), line.size());

//         // 接收服务端响应
//         char buffer[1024];
//         ssize_t size = read(sockfd, buffer, sizeof(buffer) - 1);
//         if (size > 0)
//         {
//             buffer[size] = 0;
//             std::cout << "server echo# " << buffer << std::endl;
//         }
//     }

//     // 关闭套接字
//     close(sockfd);
//     return 0;
// }

#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "Thread.hpp"
#include "InetAddr.hpp"

using namespace ThreadModule;

// 全局变量
int sockfd = 0;
pthread_t recv_tid;

// 接收线程: 循环读取服务器消息
void Recv()
{
    while (true)
    {
        char buffer[1024];
        ssize_t n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
        if (n > 0)
        {
            buffer[n] = 0;
            std::cerr << buffer << std::endl;
            std::cout << "Please Enter# ";
        }
        else if (n == 0)
        {
            std::cerr << "服务器断开连接" << std::endl;
            break;
        }
        else
        {
            std::cerr << "接收异常" << std::endl;
            break;
        }
    }
    close(sockfd);
}

// 发送线程: 读取输入发送给服务端
void Send()
{
    while (true)
    {
        std::string input;
        std::cout << "Please Enter# ";
        std::getline(std::cin, input);

        send(sockfd, input.c_str(), input.size(), 0);

        if (input == "QUIT")
        {
            pthread_cancel(recv_tid);
            break;
        }
    }
}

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

    // 1. 创建TCP套接字
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        return 2;
    }

    // 2. 连接服务器
    InetAddr server(server_ip, server_port);
    if(connect(sockfd,server.NetAddrPtr(),server.NetAddrLen())<0)
    {
        std::cerr << "connect error" << std::endl;
        return 3;
    }

    // 3. 创建收发线程
    Thread recver(Recv);
    Thread sender(Send);

    // 4. 启动线程
    recver.Start();
    sender.Start();
    recv_tid = recver.Id();

    // 5. 等待线程结束
    recver.Join();
    sender.Join();

    close(sockfd);
    return 0;
}
