#include<iostream>
#include<vector>
#include<string.h>
#include<unistd.h>

#define NUM 5
int cnt = 1000;

pthread_mutex_t glock = PTHREAD_MUTEX_INITIALIZER; // 全局锁初始化
pthread_cond_t gcond = PTHREAD_COND_INITIALIZER; // 全局条件变量初始化

void* threadrun(void* args)
{
    std::string name = static_cast<const char *>(args);
    while(true)
    {
        pthread_mutex_lock(&glock); // 给锁加锁
        pthread_cond_wait(&gcond, &glock); // 释放锁并阻塞等待唤醒,被唤醒后竞争重新获得锁
        std::cout << name << " 计算: " << cnt++ << std::endl;
        pthread_mutex_unlock(&glock); // 给锁解锁
    }
}

int main()
{
    std::vector<pthread_t> threads;
    for (int i = 0; i < NUM;i++)
    {
        pthread_t tid; // 线程ID
        char *name = new char[64];
        snprintf(name, 64, "thread-%d", i);
        int n = pthread_create(&tid, nullptr, threadrun, name);
        if(n!=0) // 线程创建失败直接跳过
            continue;
        threads.push_back(tid);
    }

    sleep(3);

    // 每隔一秒唤醒一个线程
    while(true)
    {
        // std::cout << "唤醒一个线程..." << std::endl;
        // pthread_cond_signal(&gcond);
        std::cout << "唤醒所有线程..." << std::endl;
        pthread_cond_broadcast(&gcond);
        sleep(1);
    }

    for(auto& id:threads)
    {
        int m = pthread_join(id, nullptr);
    }

    return 0;
}