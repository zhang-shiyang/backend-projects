#pragma once
#include "Mutex.hpp"
#include <iostream>
#include <pthread.h>

using namespace MutexModule;

namespace CondModule
{
    class Cond
    {
    public:
        Cond()
        {
            // 初始化条件变量
            pthread_cond_init(&_cond, nullptr);
        }

        void Wait(Mutex &mutex) // 等待条件(释锁+阻塞)
        {
            // 等待条件变量，关联互斥锁
            int n = pthread_cond_wait(&_cond, mutex.Get());
        }

        // 唤醒单个等待线程
        void Signal()
        {
            // 发送信号，唤醒一个线程
            int n = pthread_cond_signal(&_cond);
        }

        // 唤醒所有等待线程
        void Broadcast()
        {
            // 广播信号，唤醒全部线程
            int n = pthread_cond_broadcast(&_cond);
        }

        ~Cond()
        {
            // 销毁条件变量
            pthread_cond_destroy(&_cond);
        }

    private:
        pthread_cond_t _cond; // 条件变量核心对象
    };
}