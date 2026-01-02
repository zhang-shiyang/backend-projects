#include<stdio.h>
#include<unistd.h>
#include<string.h>
#include<stdlib.h>

int main()
{
    int fds[2] = {0}; 
    char buf[100]; // 缓冲区buf
    int len;

    // 创建匿名管道
    if(pipe(fds) == -1)
    {
        perror("make pipe");
        exit(1);
    }

    // 从标准输入读取99个字符，存到buf中
    while(fgets(buf,100,stdin))
    {
        len = strlen(buf);
        // 将buf中的内容写到管道中
        if(write(fds[1], buf, len) == -1)
        {
            perror("write to pipe");
            break;
        }
        // 清空缓冲区
        memset(buf, 0x00, sizeof(buf));

        // 从管道中读取100个字节，存到buf中
        if((len = read(fds[0], buf, 100)) == -1)
        {
            perror("read from pipe");
            break;
        } 

        // 将buf中的内容写到标准输出
        if(write(1, buf ,len) == -1)
        {
            perror("write to stdout");
            break;
        }
    }
    return 0;
}