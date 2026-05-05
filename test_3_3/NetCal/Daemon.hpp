#pragma once

#include <iostream>
#include <sys/stat.h>
#include <fcntl.h>
#include "Log.hpp"
#include "Common.hpp"

using namespace LogModule;
const std::string dev = "/dev/null";

// 守护进程创建
// nochdir=0 切换工作目录为/  -1不切换 ; noclose=0 重定向标准IO到空设备 -1不重定向
void Daemon(int nochdir, int noclose)
{
    // 忽略异常信号, 防止进程退出
    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);

    // 父进程退出, 子进程脱离终端
    if (fork() > 0)
        exit(0);

    // 创建新会话, 成为会话组长
    setsid();

    // 切换工作目录到根目录
    if (nochdir == 0)
        chdir("/");

    // 重定向标准输入输出错误到 /dev/null
    if (noclose == 0)
    {
        int fd = ::open(dev.c_str(), O_RDWR);
        if (fd < 0)
        {
            LOG(LogLevel::FATAL) << "open " << dev << " error";
            exit(OPEN_ERR);
        }
        dup2(fd, 0), dup2(fd, 1), dup2(fd, 2);
        close(fd);
    }
}