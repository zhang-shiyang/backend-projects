#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_compiler
{
    using namespace LogModule;
    using namespace UtilModule;

    // 编译模块: 负责调用g++编译用户代码
    class Compiler
    {
    public:
        Compiler() = default;
        ~Compiler() = default;

        // 编译指定源文件, 生成可执行程序
        static bool Compile(const std::string &file_name)
        {
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(LogLevel::ERROR) << "创建子进程失败";
                return false;
            }
            else if (pid == 0)
            {
                // 子进程: 执行编译逻辑
                umask(0);
                int _stderr = open(PathUtil::CompileError(file_name).c_str(), O_CREAT | O_WRONLY, 0644);
                if (_stderr < 0)
                {
                    LOG(LogLevel::WARNING) << "打开stderr文件失败";
                    exit(1);
                }
                
                // 标准错误重定向到文件
                dup2(_stderr, 2);

                // 替换为g++执行编译
                execlp("g++", "g++", "-o", PathUtil::Exe(file_name).c_str(), PathUtil::Src(file_name).c_str(),
                       "-D", "COMPILER_ONLINE", "-std=c++11", nullptr);

                LOG(LogLevel::ERROR) << "启动编译器g++失败";
                exit(2);
            }
            else
            {
                // 父进程: 等待子进程完成
                waitpid(pid, nullptr, 0);
                if (FileUtil::IsFileExists(PathUtil::Exe(file_name)))
                {
                    LOG(LogLevel::INFO) << PathUtil::Src(file_name) << "编译成功";
                    return true;
                }
            }
            LOG(LogLevel::ERROR) << "编译失败, 未生成可执行程序";
            return false;
        }
    };
}