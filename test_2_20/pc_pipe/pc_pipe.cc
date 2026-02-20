#include <iostream>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

void FatherWrite(int wfd)
{
    char buf[1024];
    int cnt = 5;
    while (cnt)
    {
        snprintf(buf, sizeof(buf), "I am a father, pid: %d,cnt: %d", getpid(), cnt--);
        std::cout << "[父进程] 准备写入管道：" << buf << std::endl;
        ssize_t n = write(wfd, buf, strlen(buf));
        if (n == -1)
        {
            perror("father write to pipe failed");
            break;
        }

        sleep(1);
    }
}

void ChildRead(int rfd)
{
    char buf[1024];
    while (true)
    {
        buf[0] = 0; // 清空缓冲区
        ssize_t len = read(rfd, buf, sizeof(buf) - 1);
        if (len == -1)
        {
            perror("child read to pipe failed");
            break;
        }
        else if (len == 0)
        {
            std::cout << "管道写端已关闭，子进程退出" << std::endl;
            break;
        }
        else
        {
            buf[len] = 0; // 手动加字符串结束符, 避免乱码
            std::cout << "[子进程] 从管道读取到：" << buf << std::endl;
        }
    }
}

int main()
{
    // 1. 创建管道
    int fds[2] = {0};
    int n = pipe(fds); // fds[0]:读端  fds[1]:写端
    if (n < 0)
    {
        std::cerr << "pipe create failed" << std::endl;
        return 1;
    }
    std::cout << "fds[0]:" << fds[0] << ", fds[1]:" << fds[1] << std::endl;

    // 2. 创建子进程
    pid_t id = fork();
    if (id == 0) // child
    {
        // 3. 关闭写端, 保留读端
        close(fds[1]);
        ChildRead(fds[0]);

        close(fds[0]);
        exit(0);
    }

    // father
    // 3. 关闭读端, 保留写端
    close(fds[0]);
    FatherWrite(fds[1]);
    close(fds[1]);
    std::cout << "父进程已关闭管道写端，等待子进程退出..." << std::endl;

    // 等待子进程退出, 避免僵尸进程
    int status = 0;
    waitpid(id, &status, 0);
    if (WIFEXITED(status))
    {
        std::cout << "子进程正常退出，退出码：" << WEXITSTATUS(status) << std::endl;
    }

    return 0;
}