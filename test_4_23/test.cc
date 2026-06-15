// #include <iostream>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>

// // 打印未决表
// void PrintPending(sigset_t &pending)
// {
//     printf("我是一个进程(%d), pending: ", getpid());
//     for (int signo = 31; signo >= 1; signo--) // 遍历1-31信号
//     {
//         if (sigismember(&pending, signo))
//         {
//             std::cout << "1";
//         }
//         else
//         {
//             std::cout << "0";
//         }
//     }
//     std::cout << std::endl;
// }

// void handler(int sig) // 2
// {
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
//     std::cout << "递达" << sig << "信号!" << std::endl;
//     sigset_t pending; // 出参
//     int m = sigpending(&pending);
//     PrintPending(pending);
//     std::cout << "——————————————————————————————————————————————————————————————" << std::endl;
// }

// int main()
// {
//     signal(2, handler); // Ctrl+C

//     sigset_t block, oblock; // 出参
//     sigemptyset(&block);
//     sigemptyset(&oblock);
//     for (int i = 1; i < 32; i++) // 1-31信号加入阻塞信号集
//         sigaddset(&block, i);

//     // 覆盖设置进程的信号屏蔽字，并保存旧的屏蔽字到 oblock
//     int n = sigprocmask(SIG_SETMASK, &block, &oblock);
//     std::cout << "阻塞1-31号信号!" << std::endl;

//     int cnt = 0;
//     while (true)
//     {
//         sigset_t pending; // 出参
//         int m = sigpending(&pending);
//         PrintPending(pending); // 打印当前未决信号集
//         if (cnt == 10)
//         {
//             std::cout << "已经过了10秒, 解除对1-31号信号的阻塞!" << std::endl;
//             sigprocmask(SIG_SETMASK, &oblock, nullptr); //  恢复原始屏蔽字
//         }
//         sleep(1);
//         cnt++;
//     }

//     return 0;
// }

// #include<stdio.h>
// #include<signal.h>

// int flag = 0;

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

// // 信号处理函数: 非阻塞回收所有僵尸子进程
// void handler(int sig)
// {
//     pid_t id;
//     while ((id = waitpid(-1, NULL, WNOHANG)) > 0)
//     {
//          printf("成功回收僵尸子进程,PID: %d\n", id);
//     }
//     printf("本轮子进程回收完成!父进程PID: %d\n", getpid());
// }

// int main()
// {
//     // 捕获子进程退出信号
//     signal(SIGCHLD, handler);

//     pid_t pid = fork();
//     if (pid == 0)
//     {
//         // child
//         printf("子进程启动, PID: %d\n", getpid());
//         sleep(3);
//         exit(1);
//     }

//     // father
//     while (1)
//     {
//         printf("父进程PID: %d 正在处理核心业务...\n", getpid());
//         sleep(1);
//     }

//     return 0;
// }

// #include <cstdio>
// #include <unistd.h>
// #include <signal.h>
// #include <stdlib.h>

// int main()
// {
//     struct sigaction sa;           // 定义sigaction结构体, 用于设置信号处理方式
//     sa.sa_handler = SIG_IGN;       // 设置SIGCHLD信号的处理方式为忽略
//     sigemptyset(&sa.sa_mask);      // 清空信号掩码，表示不屏蔽其他信号
//     sa.sa_flags = 0;               // 默认标志位
//     sigaction(SIGCHLD, &sa, NULL); // 将设置应用到SIGCHLD信号上

//     pid_t pid = fork();
//     if (pid == 0)
//     {
//         // child
//         printf("子进程PID: %d, 即将终止\n", getpid());
//         sleep(3);
//         exit(1);
//     }

//     // father
//     while (1)
//     {
//         printf("父进程PID: %d, 专注处理自身业务...\n", getpid());
//         sleep(1);
//     }

//     return 0;
// }

// #include <iostream>
// #include <pthread.h>
// #include <unistd.h>
// #include <string.h>

// // 新线程
// void* threadrun(void *args)
// {
//     std::string name = (const char *)args;
//     while (true)
//     {
//         sleep(1);
//         std::cout << "我是新线程: " << name << ", tid: " << pthread_self() << std::endl;
//     }

//     return nullptr;
// }

// int main()
// {
//     pthread_t tid; // 出参
//     pthread_create(&tid, nullptr, threadrun, (void *)"thread-1");

//     // 主线程
//     while (true)
//     {
//         std::cout << "我是主线程: main" << ", tid: " << pthread_self() << std::endl;
//         sleep(1);
//     }

//     return 0;
// }

// #include <iostream>
// #include <pthread.h>
// #include <unistd.h>

// // 新线程入口函数
// void *thread_run(void *arg)
// {
//     // 设置自身为分离状态，自动释放资源
//     pthread_detach(pthread_self());
//     std::cout << static_cast<const char *>(arg) << "已设置为分离状态" << std::endl;

//     return nullptr;
// }

// int main()
// {
//     pthread_t tid; // 新线程
//     if (pthread_create(&tid, nullptr, thread_run, (void *)"thread-1") != 0)
//     {
//         std::cout << "create thread error" << std::endl;
//         return 1;
//     }

//     int ret = 0;
//     sleep(1);

//     // 等待新线程必然失败
//     if (pthread_join(tid, nullptr) == 0)
//     {
//         std::cout << "thread-1 wait success" << std::endl;
//     }
//     else
//     {
//         std::cout << "thread-1 wait failed" << std::endl;
//         ret = 1;
//     }

//     return ret;
// }

// #include "Thread.hpp"
// #include <unistd.h>
// using namespace ThreadModule;

// int main()
// {
//     // 创建线程对象: 传入lambda作为线程执行函数
//     Thread t([]()
//              {
//         // 线程死循环执行任务
//         while(true)
//         {
//             char name[128];
//             pthread_getname_np(pthread_self(), name, sizeof(name));
//             std::cout << "我是一个新线程: " << name << std::endl;
//             sleep(1);
//         } });

//     // 启动线程, 开始执行
//     t.Start();
//     // 主线程休眠4秒, 让子线程运行一会儿
//     sleep(4);

//     // 终止子线程
//     t.Stop();
//     // 等待线程结束, 回收资源(已分离则不能调用)
//     t.Join();

//     return 0;
// }

// #include <cstdio>
// #include <cstdlib>
// #include <unistd.h>
// #include <pthread.h>

// int ticket = 100;
// pthread_mutex_t mutex;

// void *route(void *arg)
// {
//     char *id = (char *)arg;
//     while (1)
//     {
//         pthread_mutex_lock(&mutex);
//         if (ticket > 0)
//         {
//             usleep(1000);
//             printf("%s selles ticket: %d\n", id, ticket);
//             ticket--;
//             pthread_mutex_unlock(&mutex);
//         }
//         else
//         {
//             pthread_mutex_unlock(&mutex);
//             break;
//         }
//     }

//     return nullptr;
// }

// int main()
// {
//     pthread_t t1, t2, t3, t4;
//     pthread_mutex_init(&mutex, NULL);

//     pthread_create(&t1, NULL, route, (void *)"thread 1");
//     pthread_create(&t2, NULL, route, (void *)"thread 2");
//     pthread_create(&t3, NULL, route, (void *)"thread 3");
//     pthread_create(&t4, NULL, route, (void *)"thread 4");

//     pthread_join(t1, NULL);
//     pthread_join(t2, NULL);
//     pthread_join(t3, NULL);
//     pthread_join(t4, NULL);
//     pthread_mutex_destroy(&mutex);

//     return 0;
// }

// #include <cstdio>
// #include <cstdlib>
// #include <unistd.h>
// #include <pthread.h>
// #include "Mutex.hpp"

// using namespace MutexModule;

// int ticket = 100;
// Mutex mutex;

// void *route(void *arg)
// {
//     char *id = (char *)arg;
//     while (1)
//     {
//         LockGuard lockguard(mutex);
//         if (ticket > 0)
//         {
//             usleep(1000);
//             printf("%s selles ticket: %d\n", id, ticket);
//             ticket--;
//         }
//         else
//         {
//             break;
//         }
//     }

//     return nullptr;
// }

// int main()
// {
//     pthread_t t1, t2, t3, t4;

//     pthread_create(&t1, NULL, route, (void *)"thread 1");
//     pthread_create(&t2, NULL, route, (void *)"thread 2");
//     pthread_create(&t3, NULL, route, (void *)"thread 3");
//     pthread_create(&t4, NULL, route, (void *)"thread 4");

//     pthread_join(t1, NULL);
//     pthread_join(t2, NULL);
//     pthread_join(t3, NULL);
//     pthread_join(t4, NULL);

//     return 0;
// }

#include <iostream>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

// 静态初始化条件变量 + 互斥锁
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// 等待被唤醒的线程
void *active(void *arg)
{
    std::string name = static_cast<const char *>(arg);
    while (true)
    {
        pthread_mutex_lock(&mutex);
        // 等待唤醒，期间自动释放锁
        pthread_cond_wait(&cond, &mutex);
        std::cout << name << " 活动..." << std::endl;
        pthread_mutex_unlock(&mutex);
    }
}

int main()
{
    pthread_t t1, t2; // 出参
    // 创建两个等待线程
    pthread_create(&t1, NULL, active, (void *)"thread-1");
    pthread_create(&t2, NULL, active, (void *)"thread-2");

    sleep(3);
    // 每隔1秒广播唤醒所有
    while (true)
    {
        pthread_cond_broadcast(&cond);
        // pthread_cond_signal(&cond);
        sleep(1);
    }
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    return 0;
}