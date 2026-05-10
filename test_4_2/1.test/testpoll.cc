#include<iostream>
#include<poll.h>
#include<unistd.h>

int main()
{
    pollfd poll_fd;
    poll_fd.fd = 0;  // 监听标准输入
    poll_fd.events = POLLIN;   // 监听可读事件

    while(true)
    {   
        // poll：监听1个fd，超时1000毫秒
        int ret = poll(&poll_fd, 1, 1000);

        if(ret<0) // 调用出错
        { 
            perror("poll");
            continue;
        }
        if(ret==0) // 超时无事件
        {
            std::cout << "poll timeout" << std::endl;
            continue;
        }

        // 判断是否是可读事件就绪
        if(poll_fd.revents&POLLIN)
        {
            char buf[1024] = {0};
            read(0, buf, sizeof(buf) - 1);
            std::cout << "stdin: " << buf;
        }
    }
    return 0;
}