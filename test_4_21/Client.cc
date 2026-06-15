#include <iostream>
#include <string>
#include <memory>
#include "Common.hpp"
#include "Socket.hpp"
#include "Protocol.hpp"

using namespace SocketModule;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << proc << " server_ip server_port" << std::endl;
}

// 从控制台读取数据
void GetDaTaFromStdin(int *x, int *y, char *oper)
{
    std::cout << "Please Enter x: ";
    std::cin >> *x;
    std::cout << "Please Enter y: ";
    std::cin >> *y;
    std::cout << "Please Enter oper: ";
    std::cin >> *oper;
}

// ./client server_ip server_port
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }

    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);

    // 1. 创建客户端socket
    std::shared_ptr<Socket> client = std::make_shared<TcpSocket>();
    client->BuildTcpClientSocketMethod();

    // 2. 连接服务器
    if (client->Connect(server_ip, server_port) != 0)
    {
        std::cerr << "connect error" << std::endl;
        exit(CONNECT_ERR);
    }

    // 3. 协议处理
    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>();
    std::string resp_buffer;

    // 4. 循环交互
    while (true)
    {
        int x, y;
        char oper;
        GetDaTaFromStdin(&x, &y, &oper);

        // 构建并发送请求
        std::string req_str = protocol->BuildRequestString(x, y, oper);
        client->Send(req_str);

        // 接收并解析响应
        Response resp;
        if (!protocol->GetResponse(client, resp_buffer, &resp))
            break;

        resp.ShowResult();
    }

    // 5. 关闭连接
    client->Close();

    return 0;
}