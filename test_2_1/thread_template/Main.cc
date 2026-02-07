#include"Thread.hpp"
#include<unistd.h>

using namespace ThreadModlue;

// 传递对象
class ThreadData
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
    Thread<ThreadData> t(Count, td);
    t.Start();
    t.Detach();
    sleep(5);

    t.Stop();
    sleep(5);
    t.Join();

    return 0;
}