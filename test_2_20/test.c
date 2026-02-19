#include<stdio.h>
#include<unistd.h>
#include<string.h>
#include<stdlib.h>

int main()
{
    int fds[2] = {0}; 
    char buf[100]; 
    int len;

    // 创建匿名管道
    if(pipe(fds) == -1)
    {
        perror("make pipe");
        exit(1);
    }

    // 从stdin读取数据,存放到buf中
    while(fgets(buf,100,stdin))
    {
        len = strlen(buf);
        // 向管道中写入数据
        if(write(fds[1], buf, len) == -1)
        {
            perror("write to pipe");
            break;
        }
        // 清空缓冲区
        memset(buf, 0x00, sizeof(buf));

        // 从管道中读取数据
        if((len = read(fds[0], buf, 100)) == -1)
        {
            perror("read from pipe");
            break;
        } 

        // 向标准输出流写入数据
        if(write(1, buf ,len) == -1)
        {
            perror("write to stdout");
            break;
        }
    }
    return 0;
}