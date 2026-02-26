#pragma once

#include <iostream>
#include <pthread.h>

namespace MutexModule // 互斥锁模块
{
    class Mutex // 互斥锁封装
    {
    public:
        Mutex()
        {
            pthread_mutex_init(&_mutex, nullptr);
        }

        void Lock() // 给锁加锁
        {
            int n = pthread_mutex_lock(&_mutex);
        }

        void Unlock() // 给锁解锁
        {
            int n = pthread_mutex_unlock(&_mutex);
        }

        pthread_mutex_t *Get()
        {
            return &_mutex;
        }

        ~Mutex()
        {
            pthread_mutex_destroy(&_mutex);
        }

    private:
        pthread_mutex_t _mutex; // 锁
    };

    class LockGuard // 自动给锁加锁解锁
    {
    public:
        LockGuard(Mutex &mutex) : _mutex(mutex)
        {
            _mutex.Lock();
        }

        ~LockGuard()
        {
            _mutex.Unlock();
        }

    private:
        Mutex &_mutex;
    };
}