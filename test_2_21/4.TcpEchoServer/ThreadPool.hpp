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

    static const int gnum = 5; // 默认线程数

    template <typename T>
    class ThreadPool // 模板化线程池
    {
    private:
        // 唤醒所有休眠线程
        void WakeUpAllThread()
        {
            {
                LockGuard lockguard(_mutex); // 加锁读休眠数
                if (_sleepernum)             // 有休眠线程才唤醒
                    _cond.Broadcast();
                LOG(LogLevel::INFO) << "唤醒所有休眠线程";
            }
        }

        // 唤醒一个休眠线程
        void WakeUpOne()
        {
            _cond.Signal(); // 唤醒单个线程
            LOG(LogLevel::INFO) << "唤醒一个休眠线程";
        }

        // 初始化线程池
        ThreadPool(int num = gnum)
            : _num(num), _isrunning(false), _sleepernum(0)
        {
            for (int i = 0; i < num; i++)
            {
                _threads.emplace_back(
                    [this]()
                    {
                        HandlerTask(); // 绑定任务函数
                    });
            }
        }

        // 启动所有线程
        void Start()
        {
            if (_isrunning) // 防重复启动
                return;

            _isrunning = true; // 标记运行
            for (auto &thread : _threads)
            {
                thread.Start(); // 启动单线程
            }
        }

        // 禁用拷贝赋值
        ThreadPool(const ThreadPool<T> &) = delete;
        ThreadPool<T> &operator=(const ThreadPool<T> &) = delete;

    public:
        // 获取单例实例
        static ThreadPool<T> *GetInstance()
        {
            if (inc == nullptr) // 第一层检查
            {
                LockGuard lockguard(_lock); // 加锁保护创建
                LOG(LogLevel::DEBUG) << "获取单例...";
                if (inc == nullptr) // 第二层检查
                {
                    LOG(LogLevel::DEBUG) << "首次使用单例,创建之...";
                    inc = new ThreadPool<T>(); // 创建实例
                    inc->Start();              // 启动线程池
                }
            }
            return inc;
        }

        // 终止线程池
        void Stop()
        {
            if (!_isrunning) // 已停止则返回
                return;

            _isrunning = false; // 标记停止
            WakeUpAllThread();  // 唤醒所有线程
        }

        // 等待所有线程
        void Join()
        {
            for (auto &thread : _threads)
            {
                thread.Join(); // 回收单线程
            }
        }

        // 处理任务/休眠/退出
        void HandlerTask()
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name)); // 获取线程名

            while (true) // 循环处理任务
            {
                T t;
                {
                    LockGuard lockguard(_mutex); // 加锁保护队列

                    // 循环等待: 防虚假唤醒
                    while (_taskq.empty() && _isrunning)
                    {
                        _sleepernum++;      // 休眠数+1
                        _cond.Wait(_mutex); // 释锁休眠
                        _sleepernum--;      // 休眠数-1
                    }

                    // 退出条件: 停池+队空
                    if (!_isrunning && _taskq.empty())
                    {
                        LOG(LogLevel::INFO) << name << " 退出了, 线程池退出&&任务队列为空";
                        break; // 退出循环
                    }

                    t = _taskq.front(); // 取队头任务
                    _taskq.pop();       // 弹出任务
                }
                t(); // 解锁执行任务
            }
        }

        // 任务入队并唤醒线程
        bool Enqueue(const T &in)
        {
            if (_isrunning) // 仅运行时入队
            {
                LockGuard lockguard(_mutex); // 加锁写队列
                _taskq.push(in);             // 任务入队
                // 全休眠则唤醒
                if (_threads.size() == _sleepernum)
                    WakeUpOne();

                return true;
            }
            return false; // 入队失败
        }

        ~ThreadPool()
        {
        }

    private:
        std::vector<Thread> _threads; // 线程数组
        int _num;                     // 线程数量
        std::queue<T> _taskq;         // 任务队列
        Cond _cond;                   // 条件变量
        Mutex _mutex;                 // 互斥锁

        bool _isrunning; // 运行状态
        int _sleepernum; // 休眠线程数

        static ThreadPool<T> *inc; // 单例指针
        static Mutex _lock;        // 单例锁
    };

    // 静态成员初始化
    template <typename T>
    ThreadPool<T> *ThreadPool<T>::inc = nullptr;

    template <typename T>
    Mutex ThreadPool<T>::_lock;
}
