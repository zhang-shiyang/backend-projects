#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int main()
{
    int fds[2] = {0};
    char buf[100]; // 用户态缓冲区
    int len;

    // 1. 创建匿名管道
    if (pipe(fds) == -1)
    {
        perror("pipe create failed");
        exit(1);
    }
    printf("管道创建成功, 读端fd[0]:%d, 写端fd[1]:%d\n", fds[0], fds[1]);

    // 2. 从标准输入读取数据
    printf("请输入要写入管道的数据: ");
    if (fgets(buf, sizeof(buf), stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }

    // 3. 向管道写端写入数据
    len = strlen(buf);
    if (buf[len - 1] == '\n') // 去除fgets读取的换行符
    {
        buf[len - 1] = '\0';
        len--;
    }
    if (write(fds[1], buf, len) == -1)
    {
        perror("write to pipe failed");
        exit(1);
    }
    printf("已向管道写入 %d 字节数据: %s\n", len, buf);

    // 4. 清空用户态缓冲区，准备读取管道数据
    memset(buf, 0, sizeof(buf));

    // 5. 从管道读端读取数据
    if ((len = read(fds[0], buf, 100)) == -1)
    {
        perror("read from pipe failed");
        exit(1);
    }
    else
    {
        printf("从管道读取 %d 字节数据: %s\n", len, buf);
    }

    // 6. 关闭管道读写端
    close(fds[0]);
    close(fds[1]);
    printf("管道已关闭, 程序结束\n");

    return 0;
}