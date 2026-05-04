#include "Command.hpp"
#include "TcpServer.hpp"
#include "Dict.hpp"
#include "Route.hpp"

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
    Enable_Console_Log_Strategy();

    // 命令执行功能
    // Command cmd;
    // 方式1: bind绑定成员函数
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port,
    //     std::bind(&Command::Execute, &cmd, std::placeholders::_1, std::placeholders::_2));
    // 方式2: lambda表达式绑定

    // // 1. 创建命令执行对象
    // Command cmd;

    // // 2. 创建TCP服务器, 绑定命令执行回调
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port,
    //     [&cmd](const std::string &command, InetAddr &addr)
    //     {
    //         // 收到命令 -> 执行并返回结果
    //         return cmd.Execute(command, addr);
    //     });

    // 1. 创建TCP服务器, 绑定默认回调
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port, defaulthandler);

    // // 1. 创建字典对象
    // Dict d;

    // // 2. 加载字典文件
    // d.LoadDict();

    // // 3. 创建TCP服务器, 绑定翻译回调
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port,
    //     [&d](const std::string &word, InetAddr &client)
    //     {
    //         // 收到单词->翻译并返回结果
    //         return d.Translate(word, client);
    //     });

    // 1. 创建路由对象
    Route r;

    // 2. 创建TCP服务器，绑定路由回调
    std::unique_ptr<TcpServer> tsvr= std::make_unique<TcpServer>(port,
        [&r](const std::string& message,InetAddr& client) -> std::string
        {
            // 收到消息 -> 路由处理,返回消息
            return r.MessageRoute(message,client);
        });

    // 3. 初始化服务器
    tsvr->Init();

    // 4. 启动服务器
    tsvr->Run();

    return 0;
}