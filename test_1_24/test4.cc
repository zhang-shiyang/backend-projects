#include <iostream>
#include <unistd.h>
#include <signal.h>

// int main()
// {
//     int count = 0;
//     alarm(1); // 定时1秒钟，1秒钟后终止进程
//     while(true)
//     {
//         std::cout << "count: " << count << std::endl;
//         count++;
//     }

//     return 0;
// }

int count = 0;

void handler(int signumber)
{
    std::cout << "count: " << count << std::endl;
    exit(0);
}

int main()
{
    signal(SIGALRM, handler); // 捕捉SIGALRM信号
    alarm(1);                 // 定时1秒钟
    while (true)
    {
        count++;
    }

    return 0;
}