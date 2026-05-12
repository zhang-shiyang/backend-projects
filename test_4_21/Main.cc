#include <iostream>
#include <string>
#include "Log.hpp"
#include "Common.hpp"
#include "Reactor.hpp"
#include "Channel.hpp"
#include "Listener.hpp"
#include "Protocol.hpp"
#include "NetCal.hpp"

static void Usage(std::string proc)
{
    std::cerr << "Usage: " << proc << " port\n";
}

// ./reactorserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }

    Enable_Console_Log_Strategy();
    uint16_t port = std::stoi(argv[1]);

    // 计算器业务
    std::shared_ptr<Cal> cal = std::make_shared<Cal>();

    // 协议模块
    std::shared_ptr<Protocol> protocol = std::make_shared<Protocol>([&](Request &req)
                                                                    { return cal->Execute(req); });

    // 监听连接
    std::shared_ptr<Connection> listener = std::make_shared<Listener>(port);
    listener->RegisterHandler([&](std::string &inbuffer) -> std::string
                              {
        LOG(LogLevel::DEBUG) << "业务回调开始"; 
        std::string response_str;
        std::string package;

        // 循环解析并处理包
        while(true)
        {
            if(!protocol->Decode(inbuffer,&package))
            break;
            response_str += protocol->Execute(package);
        }

        LOG(LogLevel::DEBUG)<<"业务回调结束, 返回: \n"<<response_str;
        return response_str; });

    // 启动 Reactor 服务器
    std::unique_ptr<Reactor> reactor = std::make_unique<Reactor>();
    reactor->AddConnection(listener);
    reactor->Loop();

    return 0;
}