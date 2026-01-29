// #include <iostream>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>

// void handler(int signumber)
// {
//     std::cout << "我是: " << getpid() << ", 我获得了一个信号: " << signumber << std::endl;
// }

// int main()
// {
//     std::cout << "我是进程: " << getpid() << std::endl;
//     signal(SIGQUIT, SIG_DFL);
//     while (true)
//     {
//         std::cout << "I am a process, I am waiting signal!" << std::endl;
//         sleep(1);
//     }
//     return 0;
// }

// #include <iostream>
// #include <sys/types.h>
// #include <unistd.h>
// #include <signal.h>

// void handler(int sig)
// {
//     std::cout << "我是: " << getpid() << "，我获得了一个信号: " << sig << std::endl;
// }

// int main()
// {
//     std::cout << "我是进程: " << getpid() << std::endl;
//     signal(SIGTSTP, SIG_DFL);
//     while (true)
//     {
//         std::cout << "I am a process, I am waiting signal!" << std::endl;
//         sleep(1);
//     }
//     return 0;
// }

// #include <iostream>
// #include <sys/types.h>
// #include <unistd.h>

// int main()
// {
//     printf("我的进程pid: %d\n", getpid());
//     while (true)
//     {
//         sleep(1);
//     }
//     return 0;
// }

// #include <iostream>
// #include <signal.h>
// #include <unistd.h>

// void handler(int signumber)
// {
//     std::cout << "获取了一个信号: " << signumber << std::endl;
// }

// int main()
// {
//     signal(2, handler); // 对2号信号捕捉
//     while (true)
//     {
//         sleep(1);
//         raise(2); // 每隔一秒，给自己发送一个2号信号
//     }
//     return 0;
// }

// #include <stdio.h>
// #include <signal.h>
// #include <unistd.h>

// void handler(int sig)
// {
//     printf("catch a sig: %d\n", sig);
// }

// int main()
// {
//     signal(SIGFPE, SIG_DFL);
//     int a = 10;
//     a /= 0;
//     while (1);
//     return 0;
// }

#include <stdio.h>
#include <signal.h>

void handler(int sig)
{
    printf("catch a sig: %d\n", sig);
}

int main()
{
    signal(SIGSEGV, SIG_DFL);
    printf("aaa");
    int *p = NULL;
    *p = 100;
    while (1);
    return 0;
}

