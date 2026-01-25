#include <iostream>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

void PrintPending(sigset_t &pending)
{
    printf("我是一个进程(%d),pending: ", getpid());
    for (int signo = 31; signo >= 1; signo--)
    {
        if (sigismember(&pending, signo))
        {
            std::cout << "1";
        }
        else
        {
            std::cout << "0";
        }
    }
    std::cout << std::endl;
}

void handler(int sig)
{
    std::cout << "############################" << std::endl;
    std::cout << "递达" << sig << "信号！" << std::endl;
    sigset_t pending;
    int m = sigpending(&pending);
    PrintPending(pending);
    std::cout << "############################" << std::endl;
}
int main()
{
    signal(2, handler); // 自定义捕捉2号信号

    // 1. 屏蔽2号信号
    sigset_t block, oblock; // 屏蔽信号集
    sigemptyset(&block);
    sigemptyset(&oblock);

    sigaddset(&block, SIGINT); 
    for (int i = 1; i < 32; i++) 
        sigaddset(&block, i);

    int n = sigprocmask(SIG_SETMASK, &block, &oblock);

    // 4. 重复获取打印过程
    int cnt = 0;
    while (true)
    {
        // 2. 获取pending信号集合
        sigset_t pending;
        int m = sigpending(&pending);

        // 3. 打印
        PrintPending(pending);
        if (cnt == 10)
        {
            // 5. 恢复对2号信号的block情况
            std::cout << "解除对2号信号的屏蔽" << std::endl;
            sigprocmask(SIG_SETMASK, &oblock, nullptr);
        }

        sleep(1);
        cnt++;
    }

    return 0;
}