#include<iostream>
#include<string>
#include<memory>
#include"Socket.hpp"
#include"Common.hpp"
#include"Protocol.hpp"

using namespace SocketModule;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << proc << " server_ip server_port" << std::endl;
}

// 从控制台读取参数
void GetDaTaFromStdin(int* x,int* y ,char* oper)
{
    std::cout << "Please Enter x: ";
    std::cin >> *x;
    std::cout << "Please Enter y: ";
    std::cin >> *y;
    std::cout << "Please Enter oper: ";
    std::cin >> *oper;
}

// ./client server_ip server_port
int main(int argc,char* argv[])
{
    // 1. 检查命令行参数
    if(argc!=3)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }

    // 2. 解析命令行参数: 提取服务端IP和端口
    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);

    // 3. 创建TCP客户端套接字对象
    std::shared_ptr<Socket> client = std::make_shared<TcpSocket>();
    client->BuildTcpClientSocketMethod(); // 初始化客户端套接字

    // 4. 连接服务端
    if(client->Connect(server_ip,server_port)!=0)
    {
        std::cerr << "connect error" << std::endl;
        exit(CONNECT_ERR);
    }

    // 5. 创建协议层对象(负责请求编码、响应解码)
    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>();
    std::string resp_buffer; // 响应缓冲区

    // 6. 连接成功, 进入循环, 持续与服务端交互
    while(true)
    {
        int x, y;
        char oper;
        GetDaTaFromStdin(&x, &y, &oper); // 读取输入的参数

        // 7. 构建编码后的请求报文: 序列化参数+添加长度头
        std::string req_str = protocol->BuildRequestString(x, y, oper);
        client->Send(req_str); // 发送请求报文到服务端

        // 8. 接收并解析服务端响应
        Response resp;  // 存储解析后的响应结果
        bool res = protocol->GetResponse(client, resp_buffer, &resp);
        if(res==false) // 响应接收失败, 退出循环
            break;

        resp.ShowResult(); // 打印结果
    }

    // 9. 关闭套接字,释放资源
    client->Close();

    return 0;
}