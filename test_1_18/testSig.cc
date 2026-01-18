#include<iostream>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>


void handlerSig(int sig)
{
    std::cout << "获得了一个信号: " << sig << std::endl;
    printf("cnt: %d");
    exit(13);
}

int main()
{
    int cnt = 0;
    // for (int i = 1; i < 32; i++)
    //     signal(i, handlerSig);
    signal(SIGALRM, handlerSig);
    alarm(1);  //设定1S闹钟，1s以后，当前进程会受到一个信号

    while(true)
    {
        // std::cout << "count: " << cnt++ << std::endl; // 本质是IO, 打印效率不高!
        cnt++;
    }
    return 0;
}