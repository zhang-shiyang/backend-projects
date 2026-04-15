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

    // 日志策略抽象基类(策略模式)
    class LogStrategy
    {
    public:
        ~LogStrategy() = default;                             // 默认析构
        virtual void SyncLog(const std::string &message) = 0; // 纯虚函数: 同步输出日志
    };

    // 控制台日志策略(策略子类)
    // 功能: 日志输出到控制台, 加锁保证多线程输出下不混乱
    class ConsoleLogStrategy : public LogStrategy
    {
    public:
        ConsoleLogStrategy() {}

        // 实现控制台日志输出(线程安全)
        void SyncLog(const std::string &message) override
        {
            LockGuard lockguard(_mutex);
            std::cout << message << gsep; // 输出日志内容+换行符
        }

        ~ConsoleLogStrategy() {}

    private:
        Mutex _mutex; // 控制台输出互斥锁
    };

    const std::string defaultpath = "/var/log"; // 默认日志路径
    const std::string defaultfile = "my.log";   // 默认日志文件名

    // 文件日志策略(策略子类)
    // 功能: 日志写入文件, 自动创建目录, 加锁保证多线程写入安全
    class FileLogStrategy : public LogStrategy
    {
    public:
        // 初始化日志路径+文件名, 自动创建日志目录
        FileLogStrategy(const std::string &path = defaultpath, const std::string &file = defaultfile)
            : _path(path), _file(file)
        {
            {
                LockGuard lockguard(_mutex);
                if (std::filesystem::exists(_path)) // 路径已存在直接返回
                {
                    return;
                }

                try
                {
                    // 创建多级目录
                    std::filesystem::create_directories(_path);
                }
                catch (const std::filesystem::filesystem_error &e) // 捕获目录创建异常
                {
                    std::cerr << e.what() << std::endl; // 输出异常信息
                }
            }
        }

        // 实现文件日志写入(线程安全)
        void SyncLog(const std::string &message) override
        {
            {
                LockGuard lockguard(_mutex);
                std::string filename = _path + (_path.back() == '/' ? "" : "/") + _file; // 拼接完整日志文件名
                std::ofstream out(filename, std::ios::app);                              // 追加模式打开文件
                if (!out.is_open())                                                      // 文件打开失败直接返回
                {
                    return;
                }

                out << message << gsep; // 写入日志内容+换行符
                out.close();            // 关闭文件, 释放资源
            }
        }

        ~FileLogStrategy() {}

    private:
        std::string _path; // 日志文件存储路径
        std::string _file; // 日志文件名
        Mutex _mutex;      // 文件写入互斥锁
    };

    // 日志等级枚举类
    enum class LogLevel
    {
        DEBUG,   // 调试
        INFO,    // 信息
        WARNING, // 警告
        ERROR,   // 错误
        FATAL    // 致命
    };

    // 日志等级转字符串(便于日志输出)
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

    // 生成格式化时间戳
    // 功能: 返回"年-月-日 时:分:秒"格式的时间字符串(线程安全)
    std::string GetTimeStamp()
    {
        time_t curr = time(nullptr);  // 获取当前时间戳(秒级)
        struct tm curr_tm;            // 存储本地时间的结构体
        localtime_r(&curr, &curr_tm); // 线程安全的转换时间
        char timebuffer[128];         // 时间字符串缓冲区
        // 格式化时间: 年(+1900)、月(+1)、日、时、分、秒
        snprintf(timebuffer, sizeof(timebuffer), "%4d-%02d-%02d %02d:%02d:%02d",
                 curr_tm.tm_year + 1900, // 年（1900基准）
                 curr_tm.tm_mon + 1,     // 月（0基准）
                 curr_tm.tm_mday,
                 curr_tm.tm_hour,
                 curr_tm.tm_min,
                 curr_tm.tm_sec);

        return timebuffer; // 返回格式化时间字符串
    }

    // 日志核心类
    // 功能: 管理日志策略, 封装日志消息构建, 对外提供简洁的日志调用接口
    class Logger // 日志核心类
    {
    public:
        // 默认启用控制台日志策略
        Logger()
        {
            EnableConsoleLogStrategy();
        }

        // 切换为文件日志策略
        void EnableFileLogStrategy()
        {
            // 智能指针自动管理FileLogStrategy对象, 避免内存泄露
            _fflush_strategy = std::make_unique<FileLogStrategy>();
        }

        // 切换为控制台日志策略
        void EnableConsoleLogStrategy()
        {
            _fflush_strategy = std::make_unique<ConsoleLogStrategy>();
        }

        // 日志消息构建类(嵌套类)
        // 功能: 封装日志固定头+可变内容, 重载<<实现流示拼接, 析构时自动输出日志
        class LogMessage
        {
        public:
            // 初始化日志固定头(时间+等级+PID+文件+行号)
            LogMessage(LogLevel &level, std::string &src_name, int line_number, Logger &logger)
                : _curr_time(GetTimeStamp()), // 日志时间戳
                  _level(level),  // 日志等级
                  _pid(getpid()),   // 当前进程ID
                  _src_name(src_name), // 源码文件名(_FILE_)
                  _line_number(line_number), // 代码行号(_LINE_)
                  _logger(logger) // 关联的Logger对象(用于输出)
            {
                std::stringstream ss;
                // 拼接日志固定头: [时间][等级][PID][文件][行号] - 
                ss << "[" << _curr_time << "] "
                   << "[" << LevelStr(_level) << "] "
                   << "[" << _pid << "] "
                   << "[" << _src_name << "] "
                   << "[" << _line_number << "] "
                   << "- ";
                _loginfo = ss.str(); // 保存固定头到日志内容
            }

            // 重载<<运算符: 支持流示拼接任意类型的日志内容(如字符串, 数字)
            template <typename T>
            LogMessage &operator<<(const T &info)
            {
                std::stringstream ss;
                ss << info; // 任意类型转为字符串
                _loginfo += ss.str(); // 追加到日志内容
                return *this; // 返回自身, 支持链式调用
            }

            // 自动输出完整日志(RAII思想)
            ~LogMessage()
            {
                if (_logger._fflush_strategy) // 检查日志策略是否有效
                {
                    // 调用当前日志策略输出完整日志
                    _logger._fflush_strategy->SyncLog(_loginfo);
                }
            }

        private:
            std::string _curr_time; // 日志时间戳
            LogLevel _level;        // 日志等级
            pid_t _pid;             // 进程ID
            std::string _src_name;  // 源码文件名
            int _line_number;       // 代码行号
            std::string _loginfo;   // 完整日志内容(固定头+可变内容)
            Logger &_logger;        // 关联的Logger对象(用于调用策略输出)
        };

        // 仿函数：创建LogMessage对象(对外暴露的核心接口)
        LogMessage operator()(LogLevel level, std::string name, int line)
        {
            return LogMessage(level, name, line, *this);
        }

        ~Logger() {}

    private:
        // 日志策略智能指针: 自动管理策略对象, 支持动态切换策略
        std::unique_ptr<LogStrategy> _fflush_strategy; 
    };

    Logger logger; // 全局日志对象

// 日志调用宏(简化使用)
// 封装_FILE_(当前文件), _LINE_(当前行号), 调用时只需指定日志等级
#define LOG(level) logger(level, __FILE__, __LINE__)
// 快速切换为控制台日志策略
#define Enable_Console_Log_Strategy() logger.EnableConsoleLogStrategy()
// 快速切换为文件日志策略(守护进程专用)
#define Enable_File_Log_Strategy() logger.EnableFileLogStrategy()
}
