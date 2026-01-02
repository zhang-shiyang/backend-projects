#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define ERR_EXIT(m)         \
    do                      \
    {                       \
        perror(m);          \
        exit(EXIT_FAILURE); \
    } while (0);

int main()
{
    umask(0);
    int wfd = open("def.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (wfd == -1)
    {
        ERR_EXIT("open");
    }

    int rfd = open("FIFO", O_RDONLY);
    if (rfd == -1)
    {
        ERR_EXIT("open");
    }

    printf("读取管道FIFO, 写入文件def.txt中...\n");
    char buf[1024];
    int n;
    while ((n = read(rfd, buf, 1024)) > 0)
    {
        write(wfd, buf, n);
    }

    printf("写入成功!\n");
    close(rfd);
    close(wfd);

    return 0;
}