#include <iostream>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main()
{
    if (fork() == 0)
    {
        // 子进程
        sleep(1);
        int a = 10;
        a /= 10;
        exit(0);
    }

    // 父进程
    int status = 0;
    waitpid(-1, &status, 0); // 等待任意子进程退出
    printf("exit signal: %d, core dump: %d\n", status & 0x7F, (status >> 7) & 1);
    return 0;
}