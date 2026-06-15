// #include <stdio.h>
// #include <signal.h>
// #include <sys/types.h>
// #include <unistd.h>
// #include <stdlib.h>
// #include <sys/wait.h>

// void handler(int sig)
// {
//     pid_t id;
//     while ((id = waitpid(-1, NULL, WNOHANG)) > 0)
//     {
//         printf("wait child success: %d\n", id);
//     }
//     printf("child is quit! %d\n", getpid());
// }

// int main()
// {
//     signal(SIGCHLD, handler);
//     pid_t cid;
//     if ((cid == fork()) == 0)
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
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>

void handler(int sig)
{
    std::cout << "我是: " << getpid() << "，我获得了一个信号: " << sig << std::endl;
}

int main()
{
    std::cout << "我是进程: " << getpid() << std::endl;
    signal(SIGINT, handler);

    while (true)
    {
        std::cout << "I am a process, I am waiting signal!" << std::endl;
        sleep(1);
    }
    return 0;
}