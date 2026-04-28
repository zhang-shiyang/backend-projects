#include "BlockQueue.hpp"
#include "Task.hpp"
#include <iostream>

// 消费者: 从队列取任务并执行
void *consumer(void *args)
{
    BlockQueue<task_t> *bq = (BlockQueue<task_t> *)(args);
    while (true)
    {
        task_t t = bq->Pop();
        t();
    }
}

// 生产者: 往队列投放任务
void *productor(void *args)
{
    BlockQueue<task_t> *bq = (BlockQueue<task_t> *)(args);
    while (true)
    {
        std::cout << "生产任务: " << std::endl;
        bq->Equeue(Download);
        sleep(1);
    }
}

int main()
{
    // 创建阻塞队列
    BlockQueue<task_t> *bq = new BlockQueue<task_t>();

    // 3个生产者, 2个消费者
    pthread_t p[3], c[2];
    pthread_create(p, nullptr, productor, bq);
    pthread_create(p + 1, nullptr, productor, bq);
    pthread_create(p + 2, nullptr, productor, bq);
    pthread_create(c, nullptr, consumer, bq);
    pthread_create(c + 1, nullptr, consumer, bq);

    // 等待线程
    pthread_join(p[0], nullptr);
    pthread_join(p[1], nullptr);
    pthread_join(p[2], nullptr);
    pthread_join(c[0], nullptr);
    pthread_join(c[1], nullptr);

    delete bq;
    return 0;
}


// // 消费者: 从队列取任务并执行
// void* consumer(void* args)
// {
//     BlockQueue<Task> *bq = static_cast<BlockQueue<Task> *>(args);
//     while(true)
//     {
//         Task t = bq->Pop();
//         t.Execute();
//         std::cout << "消费任务: " << t.X() << "+" << t.Y() << "=" << t.Result() << std::endl;
//     }
// }

// // 生产者: 往队列投放任务
// void* productor(void* args)
// {
//     int x = 1, y = 1;
//     BlockQueue<Task> *bq = static_cast<BlockQueue<Task> *>(args);
//     while(true)
//     {
//         sleep(1);
//         std::cout << "生产任务: " << x << "+" << y << "=?" << std::endl;
//         Task t(x, y);
//         bq->Equeue(t);
//         x++, y++;
//     }
// }
// int main()
// {
//     // 创建阻塞队列
//     BlockQueue<Task> *bq = new BlockQueue<Task>();

//     // 单生产单消费
//     pthread_t p,c;
//     pthread_create(&p, nullptr, productor, bq);
//     pthread_create(&c, nullptr, consumer, bq);

//     // 等待线程
//     pthread_join(p, nullptr);
//     pthread_join(c, nullptr);

//     delete bq;
//     return 0;
// }