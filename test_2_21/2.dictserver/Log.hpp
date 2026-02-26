#pragma once

#include <iostream>
#include <cstdio>
#include <string>
#include <filesystem> // C++17 文件系统库
#include <fstream> // ifstream ofstream  文件IO
#include <sstream> // stringstream  字符串流
#include <memory> // 智能指针
#include <ctime>
#include <sys/types.h>
#include <unistd.h>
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
                if (std::filesystem::exists(_path)) // 如果路径已经存在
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
                std::ofstream out(filename, std::ios::app); // 用追加写入的方式打开文件
                if (!out.is_open())                         // 如果文件流没被打开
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
        default:
            return "UNKNOWN";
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
            EnableConsoleLogStrategy(); // 构造函数采用“显示器”日志刷新策略
        }

        void EnableFileLogStrategy() // 启用 “文件日志刷新策略”
        {
            _fflush_strategy = std::make_unique<FileLogStrategy>(); // 创建FileLogStrategy对象,赋值给智能指针
        }

        void EnableConsoleLogStrategy() // 启用 “显示器日志刷新策略”
        {
            _fflush_strategy = std::make_unique<ConsoleLogStrategy>();
        }

        class LogMessage // // 构建一条完整的日志消息
        {
        public:
            LogMessage(LogLevel &level, std::string &src_name, int line_number, Logger &logger)
                : _curr_time(GetTimeStamp()), _level(level), _pid(getpid()), _src_name(src_name), _line_number(line_number), _logger(logger)
            {
                // 日志的左边部分，固定
                std::stringstream ss;
                ss << "[" << _curr_time << "] "
                   << "[" << LevelStr(_level) << "] "
                   << "[" << _pid << "] "
                   << "[" << _src_name << "] "
                   << "[" << _line_number << "] "
                   << "- ";
                _loginfo = ss.str();
            }

            template <typename T>
            LogMessage &operator<<(const T &info) // <<重载
            {
                // 日志的右边部分，可变
                std::stringstream ss;
                ss << info;
                _loginfo += ss.str();
                return *this;
            }

            ~LogMessage()
            {
                if (_logger._fflush_strategy) // 检查刷新策略是否有效（非空指针）
                {
                    _logger._fflush_strategy->SyncLog(_loginfo); // 调用刷新策略的SyncLog方法，输出完整日志
                }
            }

        private:
            std::string _curr_time; // 当前时间
            LogLevel _level;        // 日志等级
            pid_t _pid;             // 进程ID
            std::string _src_name;  // 源码文件名
            int _line_number;       // 代码行号
            std::string _loginfo;   // 完整日志信息
            Logger &_logger;        // 外部Logger对象
        };

        LogMessage operator()(LogLevel level, std::string name, int line) // 仿函数
        {
            return LogMessage(level, name, line, *this); //  *this：当前Logger对象的自身引用
        }

        ~Logger() {}

    private:
        std::unique_ptr<LogStrategy> _fflush_strategy; // 独占式所有权+自动内存释放
    };

    // 全局日志对象
    Logger logger;

// 宏，简化用户操作
#define LOG(level) logger(level, __FILE__, __LINE__)
#define Enable_Console_Log_Strategy() logger.EnableConsoleLogStrategy()
#define Enable_File_Log_Strategy() logger.EnableFileLogStrategy()
}
