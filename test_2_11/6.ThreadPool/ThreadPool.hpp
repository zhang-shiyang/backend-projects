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
                _threads.emplace_back([this]()
                                      { HandlerTask(); });
            }
        }

        void Start() // 启动线程池中所有线程
        {
            if(_isrunning) // 线程池如果已运行直接返回
                return;

            _isrunning = true; 
            for (auto &thread : _threads)
            {
                thread.Start();
                LOG(LogLevel::INFO) << "start new thread success: " << thread.Name();
            }
        }

        void HandlerTask() // 线程的任务处理函数
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name)); // 获取当前线程的名称

            while (true) 
            {
                T t; 
                {
                    LockGuard lockguard(_mutex);
                    while (_taskq.empty())
                    {
                        _cond.Wait(_mutex); // 无任务时阻塞, 释放_mutex, 等待条件变量唤醒
                    }

                    // 一定有任务
                    t = _taskq.front(); // 获取任务, 任务已经是线程私有的了！！！
                    _taskq.pop();       
                }
                t(); // 处理任务
            }
        }

        ~ThreadPool()
        {
        }

    private:
        std::vector<Thread> _threads; // 线程池线程数组
        int _num;                     // 线程池线程数量
        std::queue<T> _taskq;         // 任务队列
        Cond _cond; // 条件变量
        Mutex _mutex; // 互斥锁

        bool _isrunning; // 线程池运行状态
        int _sleepernum; // 休眠线程数
    };
}
