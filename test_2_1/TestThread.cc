#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <pthread.h>
#include<thread> // C++

int main()
{
    pthread_t tid;
    pthread_create

}

// // 获取线程的ID与名字
// int flag = 100;

// void showid(pthread_t& tid)
// {
//     printf("tid: 0x%lx\n", tid);
// }

// std::string FormatID(const pthread_t &tid)
// {
//     char id[64];
//     snprintf(id, sizeof(id), "0x%lx", tid);
//     return id;
// }

// void* routine(void* args)
// {
//     std::string name = static_cast<const char *>(args);
//     pthread_t tid = pthread_self();
//     int cnt = 5;
//     while(cnt)
//     {
//         std::cout << "我是新线程, 我的名字: " << name << " 我的ID: "
//                   << FormatID(tid) << std::endl;
//         sleep(1);
//         cnt--;
//         flag++;
//     }
//     return (void *)123; // 新线程退出时候的退出码
// }

// int main()
// {
//     pthread_t tid;
//     int n = pthread_create(&tid, nullptr, routine, (void *)"thread-1");

//     showid(tid);

//     int cnt = 5;
//     while(cnt)
//     {
//         std::cout << "我是main线程, 我的名字: main thread" << " 我的ID: " 
//         << FormatID(pthread_self()) << " 我的flag: " << flag << std::endl;
//         cnt--;
//     }

//     void *ret = nullptr;
//     pthread_join(tid, &ret); // 线程等待
//     std::cout << "新线程的返回值: " << (long long int)ret << std::endl;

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
//         std::cout << "我是新进程: " << name << ", pid: " << getpid() << std::endl;
//         // int a = 10; // 线程出现异常会结束整个进程
//         // a /= 0;
//     }

//     return nullptr;
// }

// int main()
// {
//     pthread_t tid;
//     pthread_create(&tid, nullptr, threadrun, (void *)"thread-1");

//     while (true)
//     {
//         std::cout << "我是主线程..." << ", pid" << getpid() << std::endl;
//         sleep(1);
//     }

//     return 0;
// }