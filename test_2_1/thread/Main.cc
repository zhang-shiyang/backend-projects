#include "Thread.hpp"
#include <unistd.h>
using namespace ThreadModule;

int main()
{
    // _func(): 线程要执行的回调函数
    Thread t([]()
             {
        while(true) 
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name));// 获取当前线程自定义名称
            std::cout << "我是一个新线程: " << name << std::endl;
            sleep(1);
        } });

    t.Start();
    sleep(2);

    t.Stop();
    // t.Detach();
    t.Join();

    return 0;
}

// int main()
// {
//     // std::vector<Thread> threads;
//     // for (int i = 0; i < 10; i++) // 创建10个线程
//     // {
//     //     threads.emplace_back([]()
//     //                          {
//     //     while(true)
//     //     {
//     //         char name[128];
//     //         pthread_getname_np(pthread_self(), name, sizeof(name));
//     //         std::cout << "我是一个新线程: " << name << std::endl;
//     //         sleep(1);
//     //     } });
//     // }

//     // for(auto& thread:threads)
//     // {
//     //     thread.Start();
//     // }

//     // for(auto& thread:threads)
//     // {
//     //     thread.Join();
//     // }

//     Thread t([]()
//              {
//         while(true)
//         {
//             char name[128];
//             pthread_getname_np(pthread_self(), name, sizeof(name));// 获取线程名称，写入name数组
//             std::cout << "我是一个新线程: " << name << std::endl;
//             sleep(1);
//         } });

//     t.Start();
//     t.Stop();
//     t.Detach();
//     t.Join();

//     return 0;
// }