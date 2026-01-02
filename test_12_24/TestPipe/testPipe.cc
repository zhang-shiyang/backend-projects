#include <iostream>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>

// 子进程向管道写端持续发送消息
void ChildWrite(int wfd)
{
    char buffer[1024];
    int cnt = 5;
    while (cnt)
    {
        snprintf(buffer, sizeof(buffer), "I am child, pid: %d, cnt: %d", getpid(), cnt--);
        write(wfd, buffer, strlen(buffer));
        sleep(1);
    }
}

// 父进程从管道读端持续读取子进程消息
void FatherRead(int rfd)
{
    char buffer[1024];
    while (true)
    {
        // 清空缓冲区
        buffer[0] = 0;
        ssize_t n = read(rfd, buffer, sizeof(buffer) - 1);
        if (n > 0)
        {
            buffer[n] = 0;
            std::cout << "child say: " << buffer << std::endl;
        }
        else if(n==0)
        {
            std::cout << "read return: " << n << std::endl;
            std::cout << "child退出，我也退出!" << std::endl;
            break;
        }
        else 
        {
            break;
        }
    }
}

int main()
{
    // 1. 创建管道
    int fds[2] = {0}; // fds[0]:读端  fds[1]:写端
    int n = pipe(fds);
    if (n < 0)
    {
        std::cerr << "pipe error" << std::endl;
        return 1;
    }
    std::cout << "fds[0]: " << fds[0] << std::endl;
    std::cout << "fds[1]: " << fds[1] << std::endl;

    // 2. 创建子进程
    pid_t id = fork();
    if (id == 0)
    {
        // child
        // 3. 关闭读端，形成通信信道
        // 子写父读
        close(fds[0]);
        ChildWrite(fds[1]);

        close(fds[1]);
        exit(0);
    }

    // father
    // 3. 关闭写端，形成通信信道
    close(fds[1]);
    FatherRead(fds[0]);

    waitpid(id, nullptr, 0); // 等待子进程退出，并回收子进程资源
    close(fds[0]);

    return 0;
}