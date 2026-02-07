#include "Thread.hpp"
#include <unistd.h>
#include <vector>
using namespace ThreadModlue;

int main()
{
    std::vector<Thread> threads;
    for (int i = 0; i < 10; i++)
    {
        threads.emplace_back([]()
                             {
        while(true)
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name));
            std::cout << "我是一个新线程: " << name << std::endl;
            sleep(1);
        } });
    }

    for(auto& thread:threads)
    {
        thread.Start();
    }

    for(auto& thread:threads)
    {
        thread.Join();
    }

    // // 1.创建Thread对象t，传入lambda表达式（线程要执行的任务）
    // Thread t([]()
    //          {
    //     while(true)
    //     {
    //         char name[128];
    //         pthread_getname_np(pthread_self(), name, sizeof(name));// 获取线程名称，写入name数组
    //         std::cout << "我是一个新线程: " << name << std::endl;
    //         sleep(1);
    //     } });

    // // 2. 启动线程
    // t.Start();
    // t.Stop();
    // t.Detach();
    // t.Join();
    return 0;
}