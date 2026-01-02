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
    mkfifo("FIFO", 0666);
    int infd = open("abc.txt", O_RDONLY);
    if (infd == -1)
    {
        ERR_EXIT("open");
    }

    int outfd = open("FIFO", O_WRONLY);
    if (outfd == -1)
    {
        ERR_EXIT("open");
    }

    printf("读取文件abc.txt, 写入管道FIFO中...\n");
    // 将文件abc.txt的内容拷贝至命名管道文件FIFO
    char buf[1024];
    int n;
    while ((n = read(infd, buf, 1024)) > 0) // n表示读取到的字节数
    {
        write(outfd, buf, n);
    }
    printf("写入成功!\n");

    close(infd);
    close(outfd);

    return 0;
}
