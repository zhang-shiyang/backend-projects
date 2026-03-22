#include "NetCal.hpp"
#include "Daemon.hpp"
#include "TcpServer.hpp"
#include "Protocol.hpp"

void Usage(std::string proc)
{
    std::cout << "Usage: " << proc << " port" << std::endl;
}

// ./tcpserver 8080(指定服务端监听端口)
int main(int argc, char *argv[])
{
    // 1. 检验命令行参数
    if (argc != 2)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }
    std::cout << "服务器已经启动, 已经是一个守护进程了" << std::endl;

    // 2. 将进程转为守护进程: 后台运行
    //Daemon(0, 0);
    // 启用文件日志策略: 向文件中写入
    Enable_File_Log_Strategy();

    // 3. 分层初始化: 业务层->协议层->服务层(解耦)
    // 3.1 业务层: 创建计算器对象
    std::unique_ptr<Cal> cal = std::make_unique<Cal>();

    // 3.2 协议层: 创建协议对象, 注入业务层计算逻辑
    std::unique_ptr<Protocol> protocol = std::make_unique<Protocol>(
        // lambda表达式: 适配Protocol要求的func_t类型(接收Request, 返回Response)
        [&cal](Request &req) -> Response
        {
            // 调用计算器的Execute方法执行运算,返回响应结果
            return cal->Execute(req);
        });

    // 3.3 服务层: 创建TCP服务端对象, 注入协议层请求处理逻辑
    std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(
        std::stoi(argv[1]), // 转换命令行参数为监听端口(整数)
        // lambda表达式: 适配TcpServer要求的ioservice_t类型(处理客户端连接)
        [&protocol](std::shared_ptr<Socket> &sock, InetAddr &client)
        {
            // 调用协议层的GetRequest方法: 处理客户端请求、解析、运算、返回响应
            protocol->GetRequest(sock, client);
        });

    // 4. 启动TCP服务端: 进行监听-接受连接-处理请求的主循环
    tsvr->Start();

    return 0;
}