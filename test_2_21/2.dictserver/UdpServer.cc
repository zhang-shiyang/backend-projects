#include <iostream>
#include <memory>
#include "UdpServer.hpp"
#include "Dict.hpp"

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

    // 1. 创建字典对象
    Dict d;

    // 2. 加载字典文件
    d.LoadDict();

    // 3. 创建服务器，绑定翻译回调
    std::unique_ptr<UdpServer> usvr = std::make_unique<UdpServer>(port,
        [&d](const std::string &word, InetAddr &client)
        {
            // 收到单词->翻译并返回结果
            return d.Translate(word, client);
        });

    // 4. 初始化服务器
    usvr->Init();

    // 5. 启动服务器
    usvr->Start();

    return 0;
}

// #include <iostream>
// #include <memory>
// #include "UdpServer.hpp"

// // 默认回调: 回复 hello + 消息
// std::string defaulthandler(const std::string &msg, InetAddr &)
// {
//     return "hello, " + msg;
// }

// // ./udpserver port
// int main(int argc, char *argv[])
// {
//     if (argc != 2)
//     {
//         std::cerr << "Usage: " << argv[0] << " port" << std::endl;
//         return 1;
//     }

//     uint16_t port = std::stoi(argv[1]);
//     Enable_Console_Log_Strategy();

//     // 1. 创建UDP服务器, 绑定默认回调
//     std::unique_ptr<UdpServer> usvr = std::make_unique<UdpServer>(port, defaulthandler);

//     // 2. 初始化服务器
//     usvr->Init();

//     // 3. 启动服务器
//     usvr->Start();

//     return 0;
// }
