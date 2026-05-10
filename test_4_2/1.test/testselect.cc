#include <iostream>
#include <sys/select.h>
#include <unistd.h>

int main()
{
    // 循环监听标准输入
    while (true)
    {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(0, &rfds);

        std::cout << "> " << std::flush;
        select(1, &rfds, nullptr, nullptr, nullptr); // 阻塞等待输入

        char buf[1024] = {0};
        read(0, buf, sizeof(buf) - 1);
        std::cout << "input: " << buf;
    }

    return 0;
}