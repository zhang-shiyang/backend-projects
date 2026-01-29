// #include <stdio.h>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>
// #include <stdlib.h>
// #include <sys/wait.h>

// void handler(int sig)
// {
//     pid_t id;
//     // 持续非阻塞回收,直到无僵尸子进程
//     while ((id = waitpid(-1, NULL, WNOHANG)) > 0)
//     {
//         printf("wait child success: %d\n", id);
//     }
//     printf("child is quit! %d\n", getpid());
// }

// int main()
// {
//     signal(SIGCHLD, handler);
//     pid_t cid = fork();
//     if (cid == 0)
//     {
//         // child
//         printf("child: %d\n", getpid());
//         sleep(3);
//         exit(1);
//     }

//     while (1)
//     {
//         printf("father proc is doing some thing!\n");
//         sleep(1);
//     }

//     return 0;
// }

#include <iostream>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

void WaitAll(int num)
{
    while (true)
    {
        pid_t n = waitpid(-1, nullptr, WNOHANG);
        if (n == 0)
        {
            break;
        }
        else if (n < 0)
        {
            std::cout << "wait error" << std::endl;
            break;
        }
    }

    std::cout << "father get a signal: " << num << std::endl;
}

int main()
{
    // father
    signal(SIGCHLD, WaitAll);
    for (int i = 1; i < 10; i++) 
    {
        // 创建10个子进程
        pid_t id = fork();
        if (id == 0)
        {
            sleep(3);
            std::cout << "I am child, exit" << std::endl;
            exit(3);
        }
    }

    while (true)
    {
        std::cout << "I am father,exit" << std::endl;
        sleep(1);
    }

    return 0;
}