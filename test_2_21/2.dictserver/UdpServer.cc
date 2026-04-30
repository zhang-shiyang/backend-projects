#include <iostream>
#include <memory>
#include "UdpServer.hpp"
#include "Dict.hpp"

// 默认回调: 回复 hello+消息
std::string defaulthandler(const std::string &msg, InetAddr &)
{
    return "hello, " + msg;
}

// ./udpserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: " << argv[0] << " port" << std::endl;
        return 1;
    }

    uint16_t port = std::stoi(argv[1]);
    Enable_Console_Log_Strategy();

    // 加载翻译字典
    Dict dict;
    dict.LoadDict();

    // 创建服务器, 绑定翻译回调
    std::unique_ptr<UdpServer> usvr = std::make_unique<UdpServer>(port,
                                                                  [&dict](const std::string &word, InetAddr &client)
                                                                  {
                                                                      return dict.Translate(word, client);
                                                                  });
    usvr->Init();
    usvr->Start();

    return 0;
}

// #include <iostream>
// #include <memory>
// #include "UdpServer.hpp"

// // 默认回调: 回复 hello+消息
// std::string defaulthandler(const std::string &msg, InetAddr &)
// {
//     return "hello, " + msg;
// }

// // 用法: ./udpserver port
// int main(int argc, char *argv[])
// {
//     if (argc != 2)
//     {
//         std::cerr << "Usage: " << argv[0] << " port" << std::endl;
//         return 1;
//     }

//     uint16_t port = std::stoi(argv[1]);
//     Enable_Console_Log_Strategy();

//     // 创建并启动UDP服务器
//     std::unique_ptr<UdpServer> usvr = std::make_unique<UdpServer>(port, defaulthandler);
//     usvr->Init();
//     usvr->Start();

//     return 0;
// }
