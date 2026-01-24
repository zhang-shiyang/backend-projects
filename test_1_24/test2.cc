#include<iostream>
#include<sys/types.h>
#include<unistd.h>

int main()
{
    while(1)
    {
        std::cout << "我的进程pid: " << getpid() << std::endl;
        sleep(1);
    }

    return 0;
}