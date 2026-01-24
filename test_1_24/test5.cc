#include <iostream>
#include <functional>
#include <vector>
#include <unistd.h>
#include <signal.h>

using func_t = std::function<void()>;
int gcount = 0;
std::vector<func_t> gfuncs;

void handler(int signo)
{
    for (auto &f : gfuncs)
    {
        f();
    }
    std::cout << "gcount: " << gcount << std::endl;
    int n = alarm(1); // 重设闹钟，返回上一次闹钟的剩余时间
    std::cout << "剩余时间: " << n << std::endl;
}

int main()
{
    std::cout << "我的进程pid: " << getpid() << std::endl;
    gfuncs.push_back([]()
                     { std::cout << "我是一个内核刷新操作" << std::endl; });
    gfuncs.push_back([]()
                     { std::cout << "我是一个检测进程时间片的操作, 如果时间片到了, 我会切换进程" << std::endl; });
    gfuncs.push_back([]()
                     { std::cout << "我是⼀个内存管理操作, 定期清理操作系统内部的内存碎⽚" << std::endl; });

    alarm(1);                 // 一次性的闹钟，超时alarm会自动被取消
    signal(SIGALRM, handler); // 捕捉SIGALRM信号
    while (true)
    {
        pause(); // 暂停当前进程, 等待信号的唤醒
        std::cout << "我醒来了..." << std::endl;
        gcount++;
    }
    return 0;
}

