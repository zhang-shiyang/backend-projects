// #include <iostream>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>

// void PrintPending(sigset_t &pending) // 打印pending未决集
// {
//     printf("我是一个进程(%d), pending: ", getpid());
//     for (int signo = 31; signo >= 1; signo--) // 遍历1-31号常规变量
//     {

//         if (sigismember(&pending, signo)) // 判断signo号信号是否在pending未决集中
//         {
//             std::cout << "1"; // 未决状态->1
//         }
//         else
//         {
//             std::cout << "0"; // 非未决状态->0
//         }
//     }
//     std::cout << std::endl;
// }

// void handler(int sig)
// {
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
//     std::cout << "递达" << sig << "信号!" << std::endl; // 执行自定义处理, 100%递达
//     sigset_t pending;                                   // 定义局部变量pending，用于存储当前未决信号集
//     int m = sigpending(&pending);                       // 读取当前进程的未决信号集，写入pending变量
//     PrintPending(pending);
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
// }

// int main()
// {
//     signal(2, handler);

//     sigset_t block, oblock;
//     sigemptyset(&block);
//     sigemptyset(&oblock);
//     for (int i = 1; i < 32; i++) // 向block集合中添加1-31号所有常规信号→屏蔽所有1-31号信号(除9和19)
//         sigaddset(&block, i);

//     int n = sigprocmask(SIG_SETMASK, &block, &oblock); // 修改进程的信号屏蔽字（阻塞信号集）
//     std::cout << "屏蔽1-31号信号!" << std::endl;

//     int cnt = 0;
//     while (true)
//     {
//         sigset_t pending;
//         int m = sigpending(&pending);
//         PrintPending(pending); // 打印当前未决信号集
//         if (cnt == 10)
//         {
//             std::cout << "已经过了10秒, 解除对1-31号信号的屏蔽!" << std::endl;
//             sigprocmask(SIG_SETMASK, &oblock, nullptr); //  恢复原始屏蔽字
//         }
//         sleep(1);
//         cnt++;
//     }

//     return 0;
// }

// #include <iostream>
// #include <sys/types.h>
// #include <unistd.h>
// #include<signal.h>

// void handler(int sig)
// {
//     std::cout << "我是: " << getpid() << "，我获得了一个信号: " << sig << std::endl;
// }

// int main()
// {
//     std::cout << "我是进程: " << getpid() << std::endl;
//     signal(SIGINT, handler);

//     while(true)
//     {
//         std::cout << "I am a process, I am waiting signal!" << std::endl;
//         sleep(1);
//     }
//     return 0;
// }

// #include<stdio.h>
// #include<signal.h>

// volatile int flag = 0;
// void handler(int sig)
// {
// 	printf("change flag 0 to 1\n");
// 	flag = 1;
// }

// int main()
// {
// 	signal(2, handler);
// 	while(!flag);
// 	printf("process quit normal\n");

// 	return 0;
// }

// #include <stdio.h>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>
// #include <stdlib.h>
// #include <sys/wait.h>

// void handler(int sig)
// {
//     pid_t id;
//     // 非阻塞回收  -1:回收任意一个终止的子进程  WNOHANG:非阻塞标志
//     while ((id = waitpid(-1, NULL, WNOHANG)) > 0)  // 确保一次性回收所有已终止的子进程
//     {
//          printf("成功回收僵尸子进程，PID：%d\n", id);
//     }
//     printf("本轮子进程回收完成！父进程PID：%d\n", getpid());
// }

// int main()
// {
//     signal(SIGCHLD, handler);

//     pid_t cid = fork();
//     if (cid == 0) // child
//     {
//         printf("子进程启动，PID：%d\n", getpid());
//         sleep(3);
//         exit(1);
//     }

//     while (1)
//     {
//         printf("父进程（PID：%d）正在处理核心业务...\n", getpid());
//         sleep(1);
//     }

//     return 0;
// }

// #include<cstdio>
// #include<unistd.h>
// #include<signal.h>
// #include<stdlib.h>

// int main()
// {
//     struct sigaction sa;
//     sa.sa_handler = SIG_IGN;
//     sigemptyset(&sa.sa_mask); // // 清空信号掩码
//     sa.sa_flags = 0;
//     sigaction(SIGCHLD, &sa, NULL);

//     pid_t cid = fork();
//     if(cid==0) // 子进程
//     {
//         printf("子进程PID: %d, 即将终止\n",getpid());
//         sleep(3);
//         exit(1); // 子进程终止，会被自动清理，无僵尸
//     }

//     while(1)
//     {
//         printf("父进程PID: %d, 专注处理自身业务...\n", getpid());
//         sleep(1);
//     }

//     return 0;
// }

#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

// 共享资源 + 互斥锁
int shared_resource1 = 0;
int shared_resource2 = 0;
std::mutex mtx1, mtx2;

// 访问两个共享资源
void access_shared_resources()
{
    // 安全写法：一次性锁定多个锁
    std::unique_lock<std::mutex> lock1(mtx1, std::defer_lock);
    std::unique_lock<std::mutex> lock2(mtx2, std::defer_lock);
    std::lock(lock1, lock2);

    int cnt = 100000;
    while (cnt--)
    {
        ++shared_resource1;
        ++shared_resource2;
    }
}

// 多线程并发访问
void simulate_concurrent_access()
{
    std::vector<std::thread> threads;
    for (int i = 0; i < 10; ++i)
    {
        // 10个线程
        threads.emplace_back(access_shared_resources);
    }

    for (auto &thread : threads)
    {
        thread.join();
    }

    std::cout << "Shared Resource 1: " << shared_resource1 << std::endl;
    std::cout << "Shared Resource 2: " << shared_resource2 << std::endl;
}

int main()
{
    simulate_concurrent_access();

    return 0;
}