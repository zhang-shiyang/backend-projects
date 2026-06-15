#pragma once

// ============================================================================
// 编译模块 Compiler
// 职责: fork 子进程调用 g++ 编译用户代码, 带资源限制和超时保护
// 调用方: compile_run.hpp 中的 CompileAndRun::Start()
// ============================================================================

#include <iostream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_compiler
{
    using namespace LogModule;
    using namespace UtilModule;

    class Compiler
    {
    public:
        Compiler() = default;
        ~Compiler() = default;

        // 限制编译子进程的资源, 防止恶意代码拖垮 g++ 编译器
        static void SetCompileLimit()
        {
            // CPU 时间上限(秒)
            struct rlimit cpu_rlimit;
            cpu_rlimit.rlim_max = RLIM_INFINITY;
            cpu_rlimit.rlim_cur = kCompileTimeoutSec;
            setrlimit(RLIMIT_CPU, &cpu_rlimit);

            // 虚拟内存上限 512MB
            struct rlimit mem_rlimit;
            mem_rlimit.rlim_max = RLIM_INFINITY;
            mem_rlimit.rlim_cur = 512 * 1024 * 1024;
            setrlimit(RLIMIT_AS, &mem_rlimit);

            // 编译错误信息输出大小上限
            struct rlimit fsize_rlimit;
            fsize_rlimit.rlim_max = RLIM_INFINITY;
            fsize_rlimit.rlim_cur = kMaxOutputBytes;
            setrlimit(RLIMIT_FSIZE, &fsize_rlimit);
        }

        // 编译指定临时源文件, 成功则在 temp/ 下生成 .exe
        // @param file_name  唯一临时文件名(不含后缀)
        // @return           true=编译成功且可执行文件存在
        static bool Compile(const std::string &file_name)
        {
            // ---- 步骤1: fork 子进程, 隔离 g++ 崩溃风险 ----
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(LogLevel::ERROR) << "创建子进程失败";
                return false;
            }
            else if (pid == 0)
            {
                // ========== 编译子进程 ==========
                umask(0022);

                // 步骤2: 将 g++ 的 stderr 重定向到 .compile_error 文件
                int _stderr = open(PathUtil::CompileError(file_name).c_str(),
                                   O_CREAT | O_TRUNC | O_WRONLY, 0644);
                if (_stderr < 0)
                    exit(1);

                dup2(_stderr, 2);
                close(_stderr);

                // 步骤3: 切换到 temp/ 目录, 限制编译工作路径
                chdir(temp_path.c_str());
                SetCompileLimit();

                // 步骤4: 程序替换, 执行 g++ 编译
                // COMPILER_ONLINE 宏: tail.cpp 中用于跳过 #include "header.cpp"
                std::string src_local = file_name + ".cpp";
                std::string exe_local = file_name + ".exe";
                execlp("g++", "g++", "-o", exe_local.c_str(), src_local.c_str(),
                       "-D", "COMPILER_ONLINE", "-std=c++11", "-O2", "-Wall", nullptr);
                exit(2); // 只有 execlp 失败才会执行到这里
            }

            // ========== 父进程: 带超时等待编译完成 ==========
            int elapsed = 0;
            int status = 0;
            while (true)
            {
                // 步骤5: 非阻塞检查子进程是否退出
                pid_t ret = waitpid(pid, &status, WNOHANG);
                if (ret == pid)
                    break;
                if (ret < 0)
                    return false;

                // 步骤6: 超时则 kill 编译进程
                if (elapsed >= kCompileTimeoutSec)
                {
                    kill(pid, SIGKILL);
                    waitpid(pid, &status, 0);
                    LOG(LogLevel::WARNING) << "编译超时, 已终止编译进程";
                    return false;
                }

                sleep(1);
                ++elapsed;
            }

            // 步骤7: 检查 .exe 是否成功生成
            if (FileUtil::IsFileExists(PathUtil::Exe(file_name)))
            {
                LOG(LogLevel::INFO) << PathUtil::Src(file_name) << " 编译成功";
                return true;
            }

            LOG(LogLevel::ERROR) << "编译失败, 未生成可执行程序";
            return false;
        }
    };
}
