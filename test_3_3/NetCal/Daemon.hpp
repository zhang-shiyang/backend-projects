#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "Log.hpp"
#include "Common.hpp"

using namespace LogModule;

const std::string dev = "/dev/null"; // 空设备路径: 用于重定向守护进程的标准IO

// 守护进程创建函数: 将当前进程转为后台守护进程, 脱离终端控制
// nochdir: -1不切换工作目录, 0切换到根目录; noclose: -1不关闭标准IO, 0重定向到/dev/null
void Daemon(int nochdir, int noclose)
{
    // 忽略关键信号: 避免进程异常退出
    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);

    // 创建子进程,父进程退出, 脱离原终端的进程组
    if (fork() > 0)
        exit(0); // 父进程退出,子进程成为孤儿进程,由init进程接管

    // 创建新会话: 子进程成为会话首进程,彻底脱离原终端控制
    setsid();

    // 切换工作目录到根目录: 避免守护进程依赖原工作目录
    if (nochdir == 0)
        chdir("/");

    // 重定向标准输入/输出/错误到/dev/null: 守护进程无终端,关闭/重定向标准IO
    if (noclose == 0)
    {
        // 打开空设备文件(读写模式)
        int fd = ::open(dev.c_str(), O_RDWR);
        if (fd < 0)
        {
            LOG(LogLevel::FATAL) << "open " << dev << " errno";
            exit(OPEN_ERR);
        }
        else
        {
            dup2(fd, 0); // 重定向标准输入到/dev/null
            dup2(fd, 1); // 重定向标准输出到/dev/null
            dup2(fd, 2); // 重定向标准错误到/dev/null
            close(fd);
        }
    }
}