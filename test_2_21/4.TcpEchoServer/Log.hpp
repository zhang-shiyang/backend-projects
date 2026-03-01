#pragma once
#include <iostream>
#include <cstdio>
#include <string>
#include <filesystem> // C++17 文件系统库
#include <fstream>    // 文件IO
#include <sstream>    // 字符串流
#include <memory>     // 智能指针
#include <ctime>
#include <sys/types.h>
#include <unistd.h>
#include "Mutex.hpp"

namespace LogModule
{
    using namespace MutexModule;

    const std::string gsep = "\r\n"; // 日志换行分隔符
    class LogStrategy                // 日志策略基类
    {
    public:
        ~LogStrategy() = default;
        // 纯虚函数：日志输出接口
        virtual void SyncLog(const std::string &message) = 0;
    };

    class ConsoleLogStrategy : public LogStrategy // 控制台日志策略
    {
    public:
        ConsoleLogStrategy() {}

        // 重写：控制台输出日志
        void SyncLog(const std::string &message) override // override: 编译器自动检查重写是否正确
        {
            LockGuard lockguard(_mutex); // 加锁保证线程安全
            std::cout << message << gsep;
        }

        ~ConsoleLogStrategy() {}

    private:
        Mutex _mutex; // 控制台输出互斥锁
    };

    const std::string defaultpath = "./log";  // 默认日志路径
    const std::string defaultfile = "my.log"; // 默认日志文件名

    class FileLogStrategy : public LogStrategy // 文件日志策略
    {
    public:
        // 构造：初始化路径+创建目录
        FileLogStrategy(const std::string &path = defaultpath, const std::string &file = defaultfile)
            : _path(path), _file(file)
        {
            {
                LockGuard lockguard(_mutex);
                if (std::filesystem::exists(_path)) // 路径存在则返回
                {
                    return;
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

        // 重写：文件输出日志
        void SyncLog(const std::string &message) override
        {
            {
                LockGuard lockguard(_mutex);
                std::string filename = _path + (_path.back() == '/' ? "" : "/") + _file;
                std::ofstream out(filename, std::ios::app); // 追加模式打开文件
                if (!out.is_open())                         // 文件打开失败则返回
                {
                    return;
                }

                out << message << gsep; // 写入日志内容
                out.close();
            }
        }

        ~FileLogStrategy() {}

    private:
        std::string _path; // 日志文件路径
        std::string _file; // 日志文件名
        Mutex _mutex;      // 文件写入互斥锁
    };

    enum class LogLevel // 日志等级枚举类
    {
        DEBUG,   // 调试
        INFO,    // 信息
        WARNING, // 警告
        ERROR,   // 错误
        FATAL    // 致命
    };

    // 等级转字符串
    std::string LevelStr(LogLevel level)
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
        default:
            return "UNKNOWN";
        }
    }

    // 获取格式化时间戳
    std::string GetTimeStamp()
    {
        time_t curr = time(nullptr);  // 获取当前时间戳
        struct tm curr_tm;            // 本地时间结构体
        localtime_r(&curr, &curr_tm); // 线程安全转换时间
        char timebuffer[128];
        // 格式化时间字符串
        snprintf(timebuffer, sizeof(timebuffer), "%4d-%02d-%02d %02d:%02d:%02d",
                 curr_tm.tm_year + 1900, // 年（1900基准）
                 curr_tm.tm_mon + 1,     // 月（0基准）
                 curr_tm.tm_mday,
                 curr_tm.tm_hour,
                 curr_tm.tm_min,
                 curr_tm.tm_sec);

        return timebuffer;
    }

    class Logger // 日志核心类
    {
    public:
        Logger()
        {
            EnableConsoleLogStrategy(); // 默认启用控制台日志
        }

        void EnableFileLogStrategy() // 启用文件日志策略
        {
            // 创建文件日志对象
            _fflush_strategy = std::make_unique<FileLogStrategy>();
        }

        void EnableConsoleLogStrategy() // 启用控制台日志策略
        {
            // 创建控制台日志对象
            _fflush_strategy = std::make_unique<ConsoleLogStrategy>();
        }

        class LogMessage // 日志消息构建类
        {
        public:
            // 构造：初始化日志固定头
            LogMessage(LogLevel &level, std::string &src_name, int line_number, Logger &logger)
                : _curr_time(GetTimeStamp()), _level(level), _pid(getpid()), _src_name(src_name), _line_number(line_number), _logger(logger)
            {
                std::stringstream ss;
                ss << "[" << _curr_time << "] "
                   << "[" << LevelStr(_level) << "] "
                   << "[" << _pid << "] "
                   << "[" << _src_name << "] "
                   << "[" << _line_number << "] "
                   << "- ";
                _loginfo = ss.str(); // 拼接固定头
            }

            // 重载<<：追加日志内容
            template <typename T>
            LogMessage &operator<<(const T &info)
            {
                std::stringstream ss;
                ss << info;
                _loginfo += ss.str(); // 拼接可变内容
                return *this;
            }

            // 析构：输出完整日志
            ~LogMessage()
            {
                if (_logger._fflush_strategy) // 检查策略有效
                {
                    // 调用策略输出日志
                    _logger._fflush_strategy->SyncLog(_loginfo);
                }
            }

        private:
            std::string _curr_time; // 日志时间
            LogLevel _level;        // 日志等级
            pid_t _pid;             // 进程ID
            std::string _src_name;  // 源码文件名
            int _line_number;       // 代码行号
            std::string _loginfo;   // 完整日志信息
            Logger &_logger;        // 关联Logger对象
        };

        // 仿函数：创建日志消息对象
        LogMessage operator()(LogLevel level, std::string name, int line)
        {
            return LogMessage(level, name, line, *this);
        }

        ~Logger() {}

    private:
        std::unique_ptr<LogStrategy> _fflush_strategy; // 日志策略智能指针（自动释放）
    };

    Logger logger; // 全局日志对象

// 简化日志调用宏
#define LOG(level) logger(level, __FILE__, __LINE__)
#define Enable_Console_Log_Strategy() logger.EnableConsoleLogStrategy()
#define Enable_File_Log_Strategy() logger.EnableFileLogStrategy()
}
