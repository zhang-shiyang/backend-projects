#include<iostream>
#include<stdlib.h>
#include<signal.h>


void handlerSig(int sig)
{
    std::cout << "获得了一个信号: " << sig << std::endl;
    exit(13);
}

int main()
{
    int cnt = 0;
    // for (int i = 1; i < 32; i++)
    //     signal(i, handlerSig);
    signal(SIGALRM, handlerSig);
    //alarm(1);

    while(true)
    {
        std::cout << "count: " << cnt++ << std::endl;
    }
    return 0;
}