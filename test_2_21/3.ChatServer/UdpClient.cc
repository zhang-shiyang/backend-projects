// #include <iostream>
// #include <string>
// #include <cstring>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <arpa/inet.h>
// #include "Thread.hpp"
// #include "Mutex.hpp"
// using namespace ThreadModule;
// using namespace MutexModule;

// // 全局变量
// int sockfd = 0;
// std::string server_ip;
// uint16_t server_port = 0;
// pthread_t id;
// static Mutex mutex;
// Thread* recver_ptr = nullptr; // 线程对象

// // 接收线程: 循环读取服务端消息并打印
// void Recv()
// {
//     while (true)
//     {
//         char buffer[1024];
//         struct sockaddr_in peer;
//         socklen_t len = sizeof(peer);
//         int m = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&peer, &len);
//         if (m > 0)
//         {
//             buffer[m] = 0;

//             // 加锁打印
//             LockGuard lockguard(mutex);
//             std::cerr << buffer << std::endl;
//         }
//     }
// }

// // 发送线程: 读取用户输入并发送给服务端
// void Send()
// {
//     // 填充服务端地址
//     struct sockaddr_in server;
//     memset(&server, 0, sizeof(server));
//     server.sin_family = AF_INET;
//     server.sin_port = htons(server_port);
//     server.sin_addr.s_addr = inet_addr(server_ip.c_str());

//     // 上线通知
//     const std::string online = "inline";
//     sendto(sockfd, online.c_str(), online.size(), 0, (struct sockaddr *)&server, sizeof(server));

//     // 循环发送消息
//     while (true)
//     {
//         std::string input;
//         // 加锁打印
//         {
//             LockGuard lockguard(mutex);
//             std::cout << "Please Enter# ";
//             std::cout.flush();
//             std::getline(std::cin, input);
//         }

//         sendto(sockfd, input.c_str(), input.size(), 0, (struct sockaddr *)&server, sizeof(server));

//         // 退出处理
//         if (input == "QUIT")
//         {
//             if(recver_ptr)
//                 recver_ptr->Stop();

//             break;
//         }
//     }
// }

// // ./udpclient server_ip server_port
// int main(int argc, char *argv[])
// {
//     if (argc != 3)
//     {
//         std::cerr << "Usage: " << argv[0] << " server_ip server_port" << std::endl;
//         return 1;
//     }

//     server_ip = argv[1];
//     server_port = std::stoi(argv[2]);

//     // 1. 创建UDP套接字
//     sockfd = socket(AF_INET, SOCK_DGRAM, 0);
//     if (sockfd < 0)
//     {
//         std::cerr << "socket error" << std::endl;
//         return 2;
//     }

//     // 2. 创建收发线程
//     Thread recver(Recv);
//     Thread sender(Send);

//     // 3. 启动线程
//     recver.Start();
//     sender.Start();
//     id = recver.Id();

//     // 5. 等待线程结束
//     recver.Join();
//     sender.Join();

//     return 0;
// }


#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "Thread.hpp"
using namespace ThreadModule;

// 全局变量
int sockfd = 0;
std::string server_ip;
uint16_t server_port = 0;
pthread_t id;

// 接收线程: 循环读取服务端消息并打印
void Recv()
{
    while (true)
    {
        char buffer[1024];
        struct sockaddr_in peer;
        socklen_t len = sizeof(peer);
        int m = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&peer, &len);
        if (m > 0)
        {
            buffer[m] = 0;
            std::cerr << buffer << std::endl; 
        }
    }
}

// 发送线程: 读取用户输入并发送给服务端
void Send()
{
    // 填充服务端地址
    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(server_port);
    server.sin_addr.s_addr = inet_addr(server_ip.c_str());

    // 上线通知
    const std::string online = "inline";
    sendto(sockfd, online.c_str(), online.size(), 0, (struct sockaddr *)&server, sizeof(server));

    // 循环发送消息
    while (true)
    {
        std::string input;
        std::cout << "Please Enter# "; 
        std::getline(std::cin, input); 

        int n = sendto(sockfd, input.c_str(), input.size(), 0, (struct sockaddr *)&server, sizeof(server));

        // 退出处理
        if (input == "QUIT")
        {
            pthread_cancel(id);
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

    server_ip = argv[1];
    server_port = std::stoi(argv[2]);

    // 1. 创建UDP套接字
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "socket error" << std::endl;
        return 2;
    }

    // 2. 创建收发线程
    Thread recver(Recv);
    Thread sender(Send);

    // 3. 启动线程
    recver.Start();
    sender.Start();
    id = recver.Id();

    // 5. 等待线程结束
    recver.Join();
    sender.Join();

    return 0;
}