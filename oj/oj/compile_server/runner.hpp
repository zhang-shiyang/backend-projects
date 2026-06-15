#pragma once

// ============================================================================
// 运行模块 Runner
// 职责: fork 子进程执行用户程序, 设置资源限制, 重定向标准 IO
// 调用方: compile_run.hpp 中的 CompileAndRun::Start()
// ============================================================================

#include <iostream>
#include <unistd.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <cstdlib>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_runner
{
    using namespace LogModule;
    using namespace UtilModule;

    class Runner
    {
    public:
        Runner() = default;
        ~Runner() = default;

        // 在子进程中设置资源上限(仅对当前进程生效)
        static void SetProcLimit(int _cpu_limit, int _mem_limit)
        {
            // CPU 时间(秒), 超限 -> SIGXCPU
            struct rlimit cpu_rlimit;
            cpu_rlimit.rlim_max = RLIM_INFINITY;
            cpu_rlimit.rlim_cur = _cpu_limit;
            setrlimit(RLIMIT_CPU, &cpu_rlimit);

            // 虚拟内存(KB), 超限 -> SIGABRT
            struct rlimit mem_rlimit;
            mem_rlimit.rlim_max = RLIM_INFINITY;
            mem_rlimit.rlim_cur = _mem_limit * 1024;
            setrlimit(RLIMIT_AS, &mem_rlimit);

            // 输出文件大小, 防止刷盘
            struct rlimit fsize_rlimit;
            fsize_rlimit.rlim_max = RLIM_INFINITY;
            fsize_rlimit.rlim_cur = kMaxOutputBytes;
            setrlimit(RLIMIT_FSIZE, &fsize_rlimit);

            // 禁止 core dump
            struct rlimit core_rlimit;
            core_rlimit.rlim_cur = core_rlimit.rlim_max = 0;
            setrlimit(RLIMIT_CORE, &core_rlimit);

            // 禁止 fork, 防止 fork 炸弹
            struct rlimit nproc_rlimit;
            nproc_rlimit.rlim_cur = nproc_rlimit.rlim_max = 1;
            setrlimit(RLIMIT_NPROC, &nproc_rlimit);
        }

        // 运行用户程序并等待结束
        // @return 0=正常, 信号值=被杀死, >=128=exit非零, 负数=系统错误
        static int Run(const std::string &file_name, int cpu_limit, int mem_limit)
        {
            std::string _stdin = PathUtil::Stdin(file_name);
            std::string _stdout = PathUtil::Stdout(file_name);
            std::string _stderr = PathUtil::Stderr(file_name);

            // ---- 步骤1: 打开 IO 重定向文件 ----
            umask(0022);
            int _stdin_fd = open(_stdin.c_str(), O_RDONLY);
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0644);
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0644);

            if (_stdin_fd < 0 || _stdout_fd < 0 || _stderr_fd < 0)
            {
                LOG(LogLevel::ERROR) << "运行时打开标准文件失败";
                if (_stdin_fd >= 0) close(_stdin_fd);
                if (_stdout_fd >= 0) close(_stdout_fd);
                if (_stderr_fd >= 0) close(_stderr_fd);
                return -1;
            }

            // ---- 步骤2: fork 子进程 ----
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(LogLevel::ERROR) << "运行时创建子进程失败";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2;
            }
            else if (pid == 0)
            {
                // ========== 子进程 ==========
                // 步骤3: 重定向 stdin/stdout/stderr
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);

                // 步骤4: 限制工作目录和资源
                chdir(temp_path.c_str());
                SetProcLimit(cpu_limit, mem_limit);

                // 步骤5: 执行用户程序
                std::string exe_local = file_name + ".exe";
                execl(exe_local.c_str(), exe_local.c_str(), nullptr);
                exit(1);
            }

            // ========== 父进程 ==========
            close(_stdin_fd);
            close(_stdout_fd);
            close(_stderr_fd);

            // ---- 步骤6: 轮询等待, 检测墙钟超时 ----
            int wall_timeout = cpu_limit + kWallClockExtraSec;
            int elapsed = 0;
            int status = 0;

            while (true)
            {
                pid_t ret = waitpid(pid, &status, WNOHANG);
                if (ret == pid)
                    break;
                if (ret < 0)
                    return -2;

                // 墙钟超时: 防止死循环绕过 RLIMIT_CPU
                if (elapsed >= wall_timeout)
                {
                    kill(pid, SIGKILL);
                    waitpid(pid, &status, 0);
                    LOG(LogLevel::WARNING) << "运行墙钟超时, 已终止进程";
                    return SIGXCPU;
                }

                sleep(1);
                ++elapsed;
            }

            // ---- 步骤7: 解析退出状态 ----
            if (WIFEXITED(status))
            {
                int exit_code = WEXITSTATUS(status);
                LOG(LogLevel::INFO) << "运行完毕, exit: " << exit_code;
                return (exit_code == 0) ? 0 : (128 + exit_code);
            }

            if (WIFSIGNALED(status))
            {
                int sig = WTERMSIG(status);
                LOG(LogLevel::INFO) << "运行完毕, signal: " << sig;
                return sig;
            }

            return -2;
        }
    };
}
