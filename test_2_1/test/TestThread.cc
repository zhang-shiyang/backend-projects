
#include <iostream>
#include <pthread.h>
#include <unistd.h>

void *thread_run(void *arg)
{
    pthread_detach(pthread_self());
    std::cout << static_cast<const char *>(arg) << std::endl;

    return nullptr;
}

int main()
{
    pthread_t tid;
    if (pthread_create(&tid, nullptr, thread_run, (void*)"thread-1") != 0)
    {
        std::cout << "create thread error" << std::endl;
        return 1;
    }

    int ret = 0;
    sleep(1); ///很重要, 要让线程先分离, 再等待 

    if(pthread_join(tid,nullptr)==0)
    {
        std::cout << "pthread wait success" << std::endl;
    }
    else 
    {
        std::cout << "pthread wait failed" << std::endl;
        ret = 1;
    }

    return ret;
}

// #include <iostream>
// #include <unistd.h>
// #include <sys/types.h>
// #include <pthread.h>
// // #include<thread> // C++
// #include <string.h>
// #include <vector>
// #include <signal.h>
// #include <sys/wait.h>

// // 共享同一块内存空间
// int *p = nullptr;

// void *threadrun(void *args)
// {
//     int a = 123;
//     p = &a;
//     while(true)
//     {
//         sleep(1);
//     }
// }

// int main()
// {
//     pthread_t tid;
//     pthread_create(&tid, nullptr, threadrun, nullptr);

//     while(true)
//     {
//         std::cout << "*p: " << *p << std::endl;
//     }

//     pthread_join(tid, nullptr);
//     return 0;
// }

// // 进程间通信
// #define STACK_SIZE (1024*1024)
// static int child_func(void* arg)
// {
//     while(true)
//     {
//         printf("Child process: PID = %d\n", getpid());
//         sleep(1);
//     }
//     return 0;
// }

// int main()
// {
//     char *stack = (char *)malloc(STACK_SIZE);
//     if(stack==NULL)
//     {
//         perror("malloc");
//         exit(EXIT_FAILURE);
//     }

//     // 使用clone创建子进程
//     pid_t pid = clone(child_func, stack + STACK_SIZE, CLONE_VM | SIGCHLD, NULL);
//     if(pid==-1)
//     {
//         perror("clone");
//         free(stack);
//         exit(EXIT_FAILURE);
//     }

//     printf("Parent process: PID=%d,Child PID=%d\n", getpid(), pid);

//     // 等待子进程结束
//     if(waitpid(pid,NULL,0)==-1)
//     {
//         perror("waitpid");
//         free(stack);
//         exit(EXIT_FAILURE);
//     }

//     free(stack);
//     return 0;
// }

// 1. main函数结束，代表主线程结束，一般也代表进程结束
// 2. 新线程对应的入口函数，运行结束，代表当前线程运行结束
// 3. 一个问题：给线程传递的参数和返回值，可以是任意类型(包括对象)

// 如果主线程不想再关心新线程，而是当新线程结束的时候，让他自己释放？？
// 设置新线程为分离状态
// 技术层面:  线程默认是需要被等待的，joinable。如果不想让主线程等待新线程
// 想让新线程结束之后，自己退出，设置为分离状态(!joinable or detach)  // TODO
// 理解层面：线程分离，主分离新，新把自己分离。
// 分离的线程，依旧在进程的地址空间中，进程的所有资源，被分离的线程，依旧可以访问，可以操作。
// 主不等待新线程。
// 分离操作
// 如果线程被设置为分离状态，不需要进行join，join会失败！！

// // 创建多线程
// const int num = 10;

// void* routine(void* args)
// {
//     sleep(1);
//     std::string name = static_cast<const char *>(args);
//     delete (char *)args;

//     int cnt = 5;
//     while(cnt--)
//     {
//         std::cout << "新线程名字" << name << std::endl;
//         sleep(1);
//     }
//     return nullptr;
// }

// int main()
// {
//     std::vector<pthread_t> tids;
//     for (int i = 0; i < num;i++)
//     {
//         pthread_t tid;
//         char *id = new char[64];
//         snprintf(id, 64, "thread-%d", i);
//         int n = pthread_create(&tid, nullptr, routine, id);
//         if(n==0)
//             tids.emplace_back(tid);
//         else
//             continue;
//     }

//     for (int i = 0;i<num;i++)
//     {
//         // 一个一个的等待
//         int n = pthread_join(tids[i], nullptr);
//         if(n==0)
//         {
//             std::cout << "等待新线程成功" << std::endl;
//         }
//     }

//     return 0;
// }

// // 当线程的参数是类的对象
// class Task
// {
// public:
//     Task(int a, int b) : _a(a), _b(b) {}
//     int Execute() { return _a + _b; }
//     ~Task() {}

// private:
//     int _a;
//     int _b;
// };

// class Result
// {
// public:
//     Result(int result) : _result(result) {}
//     int GetResult() { return _result; }
//     ~Result() {}

// private:
//     int _result;
// };

// void *routine(void *args)
// {
//     Task *t = static_cast<Task *>(args);
//     Result *res = new Result(t->Execute());
//     return res;
//     // pthread_exit(res);
// }

// 线程终止的问题
// 1. 线程的入口函数, 进行return就是线程终止
// 2. 线程不能用exit()终止, exit是终止进程的, 用pthread_exit()
// 3. 线程如果被取消, 退出结果是1[PTHREAD_CANCELED]
// void* routine(void* args)
// {
//     //pthread_detach(pthread_self());
//     //std::cout << "新线程被分离" << std::endl;
//     int cnt = 5;
//     while(cnt--)
//     {
//         std::cout << "新线程名字: " << std::endl;
//         sleep(1);
//     }

//     return nullptr;
// }

// int main()
// {
//     pthread_t tid;
//     pthread_create(&tid, nullptr, routine, (void *)"thread-1");

//     int cnt = 5;
//     while(cnt--)
//     {
//         std::cout << "main线程名字: " << std::endl;
//         sleep(1);
//     }

//     int n = pthread_join(tid, nullptr);
//     if(n==0)
//     {
//         std::cout << "pthread_join success: " << strerror(n) << std::endl;
//     }
//     else
//     {
//         std::cout << "pthread_join error: " << strerror(n) << std::endl;
//     }
// }

// #include <iostream>
// #include <pthread.h>
// #include <string.h>
// #include <unistd.h>

// std::string FormatID(const pthread_t &tid)
// {
//     char id[64];
//     snprintf(id, sizeof(id), "0x%lx", tid);
//     return id;
// }

// void *routine(void *args)
// {
//     sleep(1);
//     std::string name = static_cast<const char *>(args);
//     pthread_t tid = pthread_self();
//     std::cout << "我是新线程: " << name << ", 我的ID: "
//               << FormatID(tid) << std::endl;

//     return (void *)123;
// }

// int main()
// {
//     pthread_t tid; // 新线程的ID
//     pthread_create(&tid, nullptr, routine, (void *)"thread-1");
//     std::cout << "我是线程: main, " << "我的ID: "
//               << FormatID(pthread_self())
//               << std::endl;

//     void *ret = nullptr;
//     int n = pthread_join(tid, &ret);
//     if (n == 0)
//     {
//         std::cout << "thread-1线程等待成功!" << std::endl;
//     }
//     else
//     {
//         std::cout << "thread-1线程等待失败!" << std::endl;
//     }
//     std::cout << "thread-1线程的返回值: " << (long long int)ret << std::endl;

//     return 0;
// }

// C++中的线程使用:
// void hello()
// {
//     while(true)
//     {
//         std::cout << "新线程: hello world, pid: " << getpid() << std::endl;
//         sleep(1);
//     }
// }

// int main()
// {
//     std::thread t(hello);
//     while (true)
//     {
//         std::cout << "我是主线程..." << ", pid" << getpid() << std::endl;
//         sleep(1);
//     }

//     t.join(); // 线程等待
//     return 0;
// }

// Linux中线程的使用:
// void *threadrun(void *args)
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
//     pthread_t tid;
//     pthread_create(&tid, nullptr, threadrun, (void *)"thread-1");

//     while (true)
//     {
//         std::cout << "我是主线程: main" << ", tid: " << pthread_self() << std::endl;
//         sleep(1);
//     }

//     return 0;
// }