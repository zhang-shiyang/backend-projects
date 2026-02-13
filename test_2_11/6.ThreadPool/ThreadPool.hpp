#pragma once

#include <iostream>
#include <vector>
#include <queue>

#include "Log.hpp"
#include "Thread.hpp"
#include "Cond.hpp"
#include "Mutex.hpp"

namespace ThreadPoolModule
{
    using namespace LogModule;
    using namespace ThreadModule;
    using namespace CondModule;
    using namespace MutexModule;

    static const int gnum = 5; // static: 限制作用域,只在当前文件内可见

    template <typename T>
    class ThreadPool // 线程池
    {
    public:
        ThreadPool(int num = gnum)
            : _num(num)
        {
            for (int i = 0; i < num; i++)
            {
                // 创建num个线程
                // Lambda表达式: 调用当前ThreadPool对象的HandlerTask()
                _threads.emplace_back([&this]()
                                      { HandlerTask(); });
            }
        }

        void Start() // 启动全部线程
        {
            for (auto &thread : _threads)
            {
                thread.Start();
            }
        }

        void HandlerTask() // 线程的任务处理函数
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name)); // 获取当前线程的名称

            while (true) 
            {
                sleep(1);
                LOG(LogLevel::DEBUG) << name << " is running ";
                // T t; // 取出任务
                // {
                //     LockGuard lockguard(_mutex);
                //     while (_taskq.empty())
                //     {
                //         _cond.Wait(_mutex); // 无任务时阻塞,释放_mutex,等待条件变量唤醒
                //     }

                //     // 一定有任务
                //     t = _taskq.front(); // 拷贝任务到线程私有变量t
                //     _taskq.pop();       // 从队列移除任务
                // }
                // t(); // 执行任务
            }
        }

        ~ThreadPool()
        {
        }

    private:
        std::vector<Thread> _threads; // 线程池的工作线程数组
        int _num;                     // 线程池的线程数量
        std::queue<T> _taskq;         // 任务队列
        Cond _cond;
        Mutex _mutex;
    };
}
