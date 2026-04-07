#pragma once
#include <iostream>
#include <pthread.h>

namespace MutexModule
{
    class Mutex
    {
    public:
        // 初始化互斥锁
        Mutex()
        {
            pthread_mutex_init(&_mutex, nullptr);
        }

        // 加锁: 阻塞式获取互斥锁(无锁则加锁, 有锁则等待)
        void Lock()
        {
            int n = pthread_mutex_lock(&_mutex); 
        }

        // 解锁: 释放已持有的互斥锁
        void Unlock()
        {
            int n = pthread_mutex_unlock(&_mutex); 
        }

        // 获取互斥锁指针
        pthread_mutex_t *Get()
        {
            return &_mutex;
        }

        // 销毁互斥锁, 释放系统资源
        ~Mutex()
        {
            pthread_mutex_destroy(&_mutex); 
        }

    private:
        pthread_mutex_t _mutex; // 原生互斥锁对象
    };

    // 锁守卫类(RAII风格)
    class LockGuard 
    {
    public:
        // 关联互斥锁并自动加锁
        LockGuard(Mutex &mutex) : _mutex(mutex)
        {
            _mutex.Lock();
        }

        // 自动解锁
        ~LockGuard()
        {
            _mutex.Unlock();
        }

    private:
        Mutex &_mutex; // 关联的互斥锁
    };
}