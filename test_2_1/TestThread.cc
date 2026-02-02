#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <pthread.h>
#include<thread> // C++

void hello()
{
    while(true)
    {
        std::cout << "新线程: hello world, pid: " << getpid() << std::endl;
        sleep(1);
    }
}

int main()
{
    std::thread t(hello);
    while (true)
    {
        std::cout << "我是主线程..." << ", pid" << getpid() << std::endl;
        sleep(1);
    }

    t.join(); // 线程等待
    return 0;
}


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