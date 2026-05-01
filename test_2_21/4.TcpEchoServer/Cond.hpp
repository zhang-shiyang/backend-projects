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
            pthread_cond_init(&_cond, nullptr); // 初始化条件变量
        }

         // 等待条件变量
        void Wait(Mutex &mutex)
        {
            int n = pthread_cond_wait(&_cond, mutex.Get()); // 关联互斥锁，等待信号（释锁+阻塞）
        }

         // 唤醒单个线程
        void Signal()
        {
            int n = pthread_cond_signal(&_cond); // 发信号唤醒一个线程
        }

        // 唤醒所有线程
        void Broadcast()
        {
            int n = pthread_cond_broadcast(&_cond); // 广播唤醒全部线程
        }

        ~Cond()
        {
            pthread_cond_destroy(&_cond); // 销毁条件变量
        }

    private:
        pthread_cond_t _cond; // 原生条件变量对象
    };
}