#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

// 编译器模块
namespace compilerModule
{
    // 引入工具与日志模块
    using namespace UtilModule;
    using namespace LogModule;

    class Compiler
    {
    public:
        Compiler() {}
        ~Compiler() {}

        // 编译  file_name:待编译的文件名
        // test-> ./temp/test.cpp
        // test-> ./temp/test.exe
        // test-> ./temp/test/stderr
        static bool Compile(const std::string& file_name)
        {
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(LogLevel::ERROR) << "内部错误, 创建子进程失败" << "\n";
                return false;
            }
            else if (pid == 0)
            {
                // 子进程: 调用g++再进行程序替换, 完成编译功能
                umask(0);
                // 编译时创建文件, 保存编译报错信息
                int _stderr = open(PathUtil::CompileError(file_name).c_str(), O_CREAT | O_WRONLY, 0644);
                if (_stderr < 0)
                {
                    LOG(LogLevel::WARNING) << "没有成功形成stderr文件" << "\n";
                    exit(1);
                }
                // 重定向标准错误到_stderr
                dup2(_stderr, 2);

                // 程序替换 g++ -o target src -D COMPILER_ONLINE -std=c++11   COMPILER_ONLINE: 在线编译模式
                execlp("g++", "g++", "-o", PathUtil::Exe(file_name).c_str(), PathUtil::Src(file_name).c_str(),
                       "-D", "COMPILER_ONLINE", "-std=c++11", nullptr);

                // 走到这, 说明没有执行程序替换
                LOG(LogLevel::ERROR) << "启动编译器g++失败, 可能是参数错误" << "\n";
                exit(2);
            }
            else
            {
                // 父进程, 回收子进程并检查编译是否成功
                waitpid(pid, nullptr, 0);
                if(FileUtil::IsFileExists(PathUtil::Exe(file_name)))
                {
                    LOG(LogLevel::INFO) << PathUtil::Src(file_name) << "编译成功!" << "\n";
                    return true;
                }
            }
            LOG(LogLevel::ERROR) << "编译失败, 没有形成可执行程序" << "\n";
            return false;
        }
    };
}