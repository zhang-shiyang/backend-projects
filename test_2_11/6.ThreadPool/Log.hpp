#pragma once

#include <iostream>
#include <cstdio>
#include <string>
#include <filesystem> // C++17 文件系统库
#include <fstream>
#include "Mutex.hpp"

namespace LogModule
{
    using namespace MutexModule;

    const std::string gsep = "\r\n"; // 回车换行分隔符
    class LogStrategy                // 日志策略(基类)
    {
    public:
        ~LogStrategy() = default;
        virtual void SyncLog(const std::string &message) = 0; // 纯虚函数,子类必须重写,以实现多态
    };

    class ConsoleLogStrategy : public LogStrategy // 显示器打印日志的策略(子类)
    {
    public:
        ConsoleLogStrategy() {}

        void SyncLog(const std::string &message) override // override: 编译器自动检查重写是否正确
        {
            {
                LockGuard lockguard(_mutex);
                std::cout << message << gsep;
            }
        }

        ~ConsoleLogStrategy() {}

    private:
        Mutex _mutex;
    };

    const std::string defaultpath = "./log";
    const std::string defaultfile = "my.log";
    class FileLogStrategy : public LogStrategy // 文件打印日志的策略(子类)
    {
    public:
        FileLogStrategy(const std::string &path = defaultpath, const std::string &file = defaultfile)
            : _path(path), _file(file)
        {
            {
                LockGuard lockguard(_mutex);
                if (std::filesystem::exists(_path)) // 检查路径是否存在
                {
                    return; // 跳过创建步骤
                }

                try
                {
                    std::filesystem::create_directories(_path); // 创建多级目录
                }
                catch (const std::filesystem::filesystem_error &e) // 捕获文件系统异常
                {
                    std::cerr << e.what() << std::endl;
                }
            }
        }

        void SyncLog(const std::string &message) override
        {
            {
                LockGuard lockguard(_mutex);
                std::string filename = _path + (_path.back() == '/' ? "" : "/") + _file;
                std::ofstream out(filename, std::ios::app); // 以追加模式打开一个文件用于写入
                if (!out.is_open())                         // 检查文件流是否被打开
                {
                    return; // 跳过写文件操作
                }

                out << message << gsep; // 文件已成功打开，将message和gsep写入文件
                out.close();
            }
        }

        ~FileLogStrategy() {}

    private:
        std::string _path; // 日志文件所在路径
        std::string _file; // 日志文件
        Mutex _mutex;
    };


    enum class LogLevel // 枚举类: 日志等级
    {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        FATAL
    };

    std::string LevelStr(LogLevel level) // 将日志等级转换为字符串
    {
        switch (level)
        {
        case LogLevel::DEBUG:
            return "DEBUG";
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARNING:
            return "WARNING";
        case LogLevel::ERROR:
            return "ERROR";
        case LogLevel::FATAL:
            return "FATAL";
        }
    }

    std::string GetTimeStamp() // 获取当前系统的本地时间, 并格式化为字符串返回
    {
        time_t curr = time(nullptr);  // 获取当前系统时间的时间戳
        struct tm curr_tm;            // tm结构体, 用于存储分解后的本地时间（年、月、日、时、分、秒等）
        localtime_r(&curr, &curr_tm); // 线程安全的时间转换: 将time_t转换为本地时间的tm结构体
        char timebuffer[128];
        snprintf(timebuffer, sizeof(timebuffer), "%4d-%02d-%02d %02d:%02d:%02d",
                 curr_tm.tm_year + 1900, // 从1900年开始
                 curr_tm.tm_mon + 1,     // 从0月开始
                 curr_tm.tm_mday,
                 curr_tm.tm_hour,
                 curr_tm.tm_min,
                 curr_tm.tm_sec);

        return timebuffer;
    }

    class Logger
    {
    public:
        Logger()
        {
            EnableConsoleLogStrategy();
        }

        void EnableFileLogStrategy() // 启用 “文件日志刷新策略”
        {
            _fflush_strategy = std::make_unique<FileLogStrategy>(); // 创建FileLogStrategy对象,赋值给智能指针
        }

        void EnableConsoleLogStrategy() // 启用 “显示器日志刷新策略”
        {
            _fflush_strategy = std::make_unique<ConsoleLogStrategy>();
        }

    private:
        std::unique_ptr<LogStrategy> _fflush_strategy; // 独占式所有权+自动内存释放
    }
}
