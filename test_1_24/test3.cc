#include <iostream>
#include <signal.h>
#include <unistd.h>
#include<stdlib.h>

void handler(int signumber)
{
    std::cout << "获取了一个信号: " << signumber << std::endl;
}

int main()
{
    signal(SIGABRT, handler); // 对6号信号捕捉
    while (true)
    {
        sleep(1);
        abort(); // 每隔一秒，给自己发送一个6号信号
    }
    return 0;
}