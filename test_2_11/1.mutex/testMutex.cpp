#include <iostream>
#include "Mutex.hpp"
#include <string.h>
#include <unistd.h>

using namespace MutexModule;

int ticket = 1000; // 临界资源: 多个线程并发执行 ticket-- 会导致数据错乱，需要加锁

class ThreadData // 线程参数封装
{
public:
    ThreadData(const std::string &n, Mutex &lock)
        : name(n), lockp(&lock)
    {
    }

    ~ThreadData()
    {
    }

    std::string name; // 线程名称
    Mutex *lockp;     // 互斥锁指针
};

// 加锁: 尽量加锁的范围粒度要比较细, 尽可能的不要包含太多的非临界区代码
void *route(void *arg) // 线程处理函数: 多线程抢票
{
    ThreadData *td = static_cast<ThreadData *>(arg); // 类型转换, 指针接收
    while (1)
    {
        {
            LockGuard guard(*(td->lockp)); // 自动给锁加锁解锁

            if (ticket > 0)
            {
                usleep(1000);
                printf("%s sells ticket: %d\n", td->name.c_str(), ticket);
                ticket--;
            }
            else
            {
                break;
            }
        }

        usleep(123);
    }
    return nullptr;
}

int main()
{
    Mutex lock;
    pthread_t t1, t2, t3, t4;
    ThreadData *td1 = new ThreadData("thread 1", lock); // 在堆上创建ThreadData对象
    pthread_create(&t1, NULL, route, td1);

    ThreadData *td2 = new ThreadData("thread 2", lock); // 在堆上创建ThreadData对象
    pthread_create(&t2, NULL, route, td2);

    ThreadData *td3 = new ThreadData("thread 3", lock); // 在堆上创建ThreadData对象
    pthread_create(&t3, NULL, route, td3);

    ThreadData *td4 = new ThreadData("thread 4", lock); // 在堆上创建ThreadData对象
    pthread_create(&t4, NULL, route, td4);

    pthread_join(t1, NULL); // 让主线程阻塞等待,直到线程执行完
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);
    pthread_join(t4, NULL);

    return 0;
}