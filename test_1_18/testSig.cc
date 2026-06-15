#include<iostream>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<functional>
#include<vector>

void Sched()
{
    std::cout << "我是进程调度" << std::endl;
}
void MemManger()
{
    std::cout << "我是周期性的内存管理,正在检查有没有内存问题" << std::endl;
}
void Fflush()
{
    std::cout << "我是刷新程序, 我在定期刷新内存管理, 到磁盘" << std::endl;
}

using func_t = std::function<void()>; // 函数指针
std::vector<func_t> funcs;
int timestamp = 0;

// 每隔一秒，完成一些任务
void handlerSig(int sig)
{
    timestamp++;
    std::cout << "################################" << std::endl;
    for(auto f :funcs)
        f();
    std::cout << "################################" << std::endl;
    int n = alarm(1);
}

int main()
{
    funcs.push_back(Sched);
    funcs.push_back(MemManger);
    funcs.push_back(Fflush);

    signal(SIGALRM, handlerSig);
    alarm(1);

    while(true)
    {
        pause();
    }

    return 0;
}

// void handlerSig(int sig)
// {
//     std::cout << "获得了一个信号: " << sig << std::endl;   
// }

// int main()
// {
//     signal(SIGALRM,handlerSig);
//     alarm(1);

//     while (true)
//     {
//         // 我想让进程什么都不做，就想让进程暂停
//         // 一旦来一个信号, 就唤醒一次执行方法
//         std::cout << "., " << "pid: " << getpid() << std::endl;
//         sleep(1);
//         pause();
//     }
//     return 0;
// }



// int main()
// {
//     int cnt = 0;
//     // for (int i = 1; i < 32; i++)
//     //     signal(i, handlerSig);
//     signal(SIGALRM, handlerSig);
//     alarm(1);  //设定1S闹钟，1s以后，当前进程会受到一个信号

//     while(true)
//     {
//         // std::cout << "count: " << cnt++ << std::endl; // 本质是IO, 打印效率不高!
//         cnt++;
//     }
//     return 0;
// }