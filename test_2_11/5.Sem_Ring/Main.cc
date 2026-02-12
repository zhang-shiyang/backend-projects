#include <iostream>
#include <pthread.h>
#include <unistd.h>

#include "RingQueue.hpp"

struct threaddata // 线程参数封装
{
    RingQueue<int> *rq; // 循环队列指针
    std::string name;   // 线程名称
};

Mutex g_mutex;

void *consumer(void *args)
{
    threaddata *td = static_cast<threaddata *>(args);

    while (true)
    {
        sleep(3);
        int t = 0;
        td->rq->Pop(&t); // 1.消费任务

        std::cout << td->name << "消费者拿到了一个数据: " << t << std::endl; // 2.处理任务
        // t();
    }
}

int data = 1;
void *productor(void *args)
{
    threaddata *td = static_cast<threaddata *>(args);

    while (true)
    {
        sleep(2);
        std::cout << td->name << " 生产了一个任务: " << data << std::endl; // 1. 获得任务
        td->rq->Equeue(data);                                              // 2. 生产任务

        data++;
    }
}

int main()
{
    RingQueue<int> *rq = new RingQueue<int>(); // 动态创建环形队列对象

    pthread_t c[2], p[3];
    threaddata *td1 = new threaddata(); // 动态创建线程参数结构体
    td1->name = "cthread-1";
    td1->rq = rq;
    pthread_create(c, nullptr, consumer, td1);

    threaddata *td2 = new threaddata(); // 动态创建线程参数结构体
    td2->name = "cthread-2";
    td2->rq = rq;
    pthread_create(c + 1, nullptr, consumer, td2);

    threaddata *td3 = new threaddata(); // 动态创建线程参数结构体
    td3->name = "cthread-13";
    td3->rq = rq;
    pthread_create(p, nullptr, productor, td3);

    threaddata *td4 = new threaddata(); // 动态创建线程参数结构体
    td4->name = "cthread-4";
    td4->rq = rq;
    pthread_create(p + 1, nullptr, productor, td4);

    threaddata *td5 = new threaddata(); // 动态创建线程参数结构体
    td5->name = "cthread-5";
    td5->rq = rq;
    pthread_create(p + 2, nullptr, productor, td5);

    pthread_join(c[0], nullptr);
    pthread_join(c[1], nullptr);
    pthread_join(p[0], nullptr);
    pthread_join(p[1], nullptr);
    pthread_join(p[2], nullptr);

    delete rq;
    delete td1;
    delete td2;
    delete td3;
    delete td4;
    delete td5;
    return 0;
}