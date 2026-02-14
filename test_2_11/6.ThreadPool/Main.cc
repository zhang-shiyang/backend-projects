#include"Log.hpp"
#include"ThreadPool.hpp"
#include"Task.hpp"

#include<memory>

using namespace LogModule;
using namespace ThreadPoolModule;

int main()
{
    Enable_Console_Log_Strategy();
    int count= 10;
    while(count) // 添加10个任务
    {
        sleep(1);
        ThreadPool<task_t>::GetInstance()->Enqueue(Download); // 懒汉单例模式: 仅在使用的时候才创建
        count--;
    }

    ThreadPool<task_t>::GetInstance()->Stop();
    ThreadPool<task_t>::GetInstance()->Join();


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