#include "Daemon.hpp"
#include "Protocol.hpp"
#include "TcpServer.hpp"
#include "NetCal.hpp"

void Usage(std::string proc)
{
    std::cout << "Usage: " << proc << " port" << std::endl;
}

// ./tcpserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }

    Enable_Console_Log_Strategy();
    //Enable_File_Log_Strategy();

    std::cout << "服务器已启动" << std::endl;
    // std::cout << "服务器已启动, 已成为守护进程" << std::endl;

    // 后台守护进程(可选)
    // Daemon(0, 0);

    // 1. 业务层: 计算器
    std::unique_ptr<Cal> cal = std::make_unique<Cal>();

    // 2. 协议层: 绑定计算逻辑
    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>(
        [&cal](Request &req) -> Response
        {
            return cal->Execute(req);
        });

    // 3. 服务层: 绑定IO处理
    std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(std::stoi(argv[1]), 
        [&protocol](std::shared_ptr<Socket> &sock, InetAddr &client)
        {
            protocol->GetRequest(sock, client);
        });

    // 4. 启动服务
    tsvr->Start();

    return 0;
}