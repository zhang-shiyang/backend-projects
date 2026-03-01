#pragma once
#include <iostream>
#include <pthread.h>

namespace MutexModule 
{
    class Mutex 
    {
    public:
        Mutex()
        {
            // 初始化互斥锁
            pthread_mutex_init(&_mutex, nullptr);
        }

        void Lock() // 加锁
        {
            // 阻塞加锁
            int n = pthread_mutex_lock(&_mutex);
        }

        void Unlock() // 解锁
        {
            // 释放锁
            int n = pthread_mutex_unlock(&_mutex);
        }

        pthread_mutex_t *Get()
        {
            // 获取锁原生指针
            return &_mutex;
        }

        ~Mutex()
        {
            // 销毁互斥锁
            pthread_mutex_destroy(&_mutex);
        }

    private:
        pthread_mutex_t _mutex; // 原生互斥锁对象
    };

    class LockGuard // 锁守卫(RAII)
    {
    public:
        // 构造：自动加锁
        LockGuard(Mutex &mutex) : _mutex(mutex)
        {
            _mutex.Lock();
        }

        // 析构：自动解锁
        ~LockGuard()
        {
            _mutex.Unlock();
        }

    private:
        Mutex &_mutex; // 关联的互斥锁
    };
}