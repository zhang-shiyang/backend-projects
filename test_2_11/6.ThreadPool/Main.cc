#include"Log.hpp"
#include"ThreadPool.hpp"
#include<memory>

using namespace LogModule;
using namespace ThreadPoolModule;

int main()
{
    Enable_Console_Log_Strategy();
    
    ThreadPool<int> *tp = new ThreadPool<int>();
    tp->Start();
    sleep(10);

    // 采用宏,不用传文件和行号
    // Enable_File_Log_Strategy();
    // LOG(LogLevel::DEBUG)<<"张世洋666";
    // Enable_Console_Log_Strategy();
    // LOG(LogLevel::DEBUG)<<"hello";

    // 用智能指针托管LogStrategy（日志策略基类）的子类对象
    // std::unique_ptr<LogStrategy> strategy = std::make_unique<ConsoleLogStrategy>();
    // std::unique_ptr<LogStrategy> strategy = std::make_unique<FileLogStrategy>();
    // strategy->SyncLog("hello log");

    // logger.EnableFileLogStrategy();
    // logger(LogLevel::DEBUG, "main.cc", 10) << "张世洋" << 1234;
    // logger(LogLevel::DEBUG, "main.cc", 11) << "hello world" ;
    return 0;
}