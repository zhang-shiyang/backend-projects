#include "Command.hpp"
#include "TcpServer.hpp"
#include "Dict.hpp"

// 默认业务回调函数
std::string defaulthandler(const std::string &word, InetAddr &addr)
{
    LOG(LogLevel::DEBUG) << "回调到了defaulthandler";
    std::string s = "haha, ";
    s += word;
    return s;
}

// 打印程序使用帮助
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

    Enable_Console_Log_Strategy(); // 启用控制台日志输出

    // 命令执行功能
    Command cmd;
    // 方式1: bind绑定成员函数
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port,
    //     std::bind(&Command::Execute, &cmd, std::placeholders::_1, std::placeholders::_2));
    // 方式2: lambda表达式绑定
    // std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port, [&cmd](const std::string &command, InetAddr &addr)
    //                                                               { return cmd.Execute(command, addr); });

    // 翻译功能
    Dict d;
    d.LoadDict(); // 加载字典文件
    // 创建TCP服务器，绑定翻译回调
    std::unique_ptr<TcpServer> tsvr = std::make_unique<TcpServer>(port, [&d](const std::string &word, InetAddr &addr)
                                                                  { return d.Translate(word, addr); });

    tsvr->Init(); // 初始化服务器
    tsvr->Run();  // 启动服务器

    return 0;
}