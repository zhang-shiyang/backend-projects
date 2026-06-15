#include "SelectServer.hpp"
#include "Dict.hpp"

// 默认回调: 回复 haha + 消息
std::string defaulthandler(const std::string &msg, InetAddr &)
{
    return "haha, " + msg;
}

// 打印帮助提示
void Usage(std::string proc)
{
    std::cerr << "Usage: " << proc << " port" << std::endl;
}

// ./tcpserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        Usage(argv[0]);
        exit(USAGE_ERR);
    }

    uint16_t port = std::stoi(argv[1]);

    // 1. 创建TCP服务器, 绑定默认回调
    std::unique_ptr<SelectServer> tsvr = std::make_unique<SelectServer>(port, defaulthandler);

    // 2. 启动服务器
    tsvr->Start();  

    return 0;
}