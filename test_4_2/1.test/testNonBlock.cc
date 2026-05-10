#include <iostream>
#include <unistd.h> // read
#include <fcntl.h>  //

// 设置文件描述符为非阻塞
void SetNoBlock(int fd)
{
    int f1 = fcntl(fd, F_GETFL);
    if(f1<0)
        return;

    fcntl(fd, F_SETFL, f1 | O_NONBLOCK);
}

int main()
{

    SetNoBlock(0);  // 标准输入非阻塞
    char buffer[1024];

    while (true)
    {
        ssize_t n = read(0, buffer, sizeof(buffer));
        if (n > 0)
        {
            buffer[n - 1] = 0;
            std::cout << buffer << std::endl;
        }
        else if(n==0)
        {
            break;
        }
        else
        {
            // 无数据/被信号打断 → 继续轮询
            if (errno == EAGAIN || errno == EINTR)
            {
                std::cout << "数据未就绪..." << std::endl;
                sleep(1);
            }
            else 
            {
                break; // 真错误
            }
        }
    }
    return 0;
}
