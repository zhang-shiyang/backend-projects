#include <iostream>
#include <unistd.h> // read
#include <fcntl.h>  //

// 将文件描述符fd设置为非阻塞模式
void SetNonBlock(int fd)
{
    // 获取fd当前的状态标志
    int f1 = fcntl(fd, F_GETFL);
    if (f1 < 0) // fcntl调用失败
    {
        perror("fcntl");
        return;
    }
    // 给fd加上非阻塞模式
    fcntl(fd, F_SETFL, f1 | O_NONBLOCK);
}

int main()
{
    // 给标准输入设置非阻塞: 有数据就读, 没数据立即返回
    SetNonBlock(0);

    char buffer[1024];
    while (true)
    {
        // Linux中ctrl+d标识输入结束, read返回0, 类似读到文件结尾
        // 读取输入, 存入缓冲区
        ssize_t n = read(0, buffer, sizeof(buffer));
        if (n > 0)
        {
            buffer[n - 1] = 0;
            std::cout << buffer << std::endl;
        }
        else if (n < 0)
        {
            // 错误码
            if (errno == EAGAIN || errno == EWOULDBLOCK) // 数据没有准备好
            {
                std::cout << "数据没有准备好..." << std::endl;
                sleep(1);
            }
            else if (errno == EINTR) // 被信号打断
            {
                continue;
            }
            else // 真正的read出错
            {
            }
        }
        else
        {
            break;
        }
    }
    return 0;
}