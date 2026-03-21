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
    if(argc!=3)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }
    std::string server_ip = argv[1];
    uint16_t server_port = std::stoi(argv[2]);
    std::shared_ptr<Socket> client = std::make_shared<TcpSocket>();
    client->BuildTcpClientSocketMethod();

    if(client->Connect(server_ip,server_port)!=0)
    {
        std::cerr << "connect error" << std::endl;
        exit(CONNECT_ERR);
    }

    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>();
    std::string resp_buffer;

    // 连接服务器成功
    while(true)
    {
        int x, y;
        char oper;
        GetDaTaFromStdin(&x, &y, &oper);
        std::string req_str = protocol->BuildRequestString(x, y, oper);
        client->Send(req_str);
        Response resp;
        bool res = protocol->GetResponse(client, resp_buffer, &resp);
        if(res==false)
            break;

        resp.ShowResult();
    }
    client->Close();

    return 0;
}