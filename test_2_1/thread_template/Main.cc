#include"Thread.hpp"
#include<unistd.h>

using namespace ThreadModule;

class ThreadData // 线程数据
{
public:
    pthread_t tid;
    std::string name;
};

void Count(ThreadData td)
{
    while(true)
    {
        std::cout << "我是一个新线程" << std::endl;
        sleep(1);
    }
}

int main()
{
    ThreadData td;
    Thread<ThreadData> t(Count, td); // 传递类对象
    t.Start();
    // t.Detach();
    t.Stop();
    t.Join();

    return 0;
}