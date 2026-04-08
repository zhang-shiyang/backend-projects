#pragma once

#include <iostream>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <cstdlib>
#include"../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace runnerModule
{
    using namespace UtilModule;
    using namespace LogModule;

    class Runner
    {
    public:
        Runner() {}
        ~Runner() {}

    public:
        // 设置进程限制
        static void SetProcLimit(int _cpu_limit, int _mem_limit)
        {
            // 设置CPU时间限制
            struct rlimit cpu_rlimit;            // 出参
            cpu_rlimit.rlim_max = RLIM_INFINITY; // 硬限制: 无限制
            cpu_rlimit.rlim_cur = _cpu_limit;    // 软限制：实际上限(秒)
            setrlimit(RLIMIT_CPU, &cpu_rlimit);

            // 设置内存限制
            struct rlimit mem_rlimit;
            mem_rlimit.rlim_max = RLIM_INFINITY;
            mem_rlimit.rlim_cur = _mem_limit * 1024; // KB
            setrlimit(RLIMIT_AS, &mem_rlimit);
        }

        static int Run(const std::string &file_name, int cpu_limit, int mem_limit)
        {
            // 1. 获取各种文件路径
            std::string _execute = PathUtil::Exe(file_name);
            std::string _stdin = PathUtil::Stdin(file_name);
            std::string _stdout = PathUtil::Stdout(file_name);
            std::string _stderr = PathUtil::Stderr(file_name);

            // 2. 创建并打开三个文件, 用于重定向
            umask(0);
            int _stdin_fd = open(_stdin.c_str(), O_CREAT | O_RDONLY, 0644);   // 只读
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_WRONLY, 0644); // 只写
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_WRONLY, 0644); // 只写
            if (_stdin_fd < 0 || _stdout_fd < 0 || _stderr_fd < 0)
            {
                LOG(LogLevel::ERROR) << "运行时打开标准文件失败" << "\n";
                return -1; // 代表打开文件失败
            }

            // 3. 创建子进程, 子进程去执行程序, 父进程监控
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(LogLevel::ERROR) << "运行时创建子进程失败" << "\n";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2; // 代表创建子进程失败
            }
            else if (pid == 0)
            {
                // 子进程
                // 进行重定向
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);
                SetProcLimit(cpu_limit, mem_limit);
                execl(_execute.c_str() /*我要执行谁*/, _execute.c_str() /*我想在命令行上如何执行该程序*/, nullptr);

                // 走到这里说明进程替换失败
                exit(1);
            }
            else
            {
                // 父进程
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);

                int status = 0;           // 出参
                waitpid(pid, &status, 0); // 阻塞等待子进程退出
                LOG(LogLevel::INFO) << "运行完毕,info: " << (status & 0x7F) << "\n";
                return status & 0x7F; // 返回状态码
            }
        }
    };
}