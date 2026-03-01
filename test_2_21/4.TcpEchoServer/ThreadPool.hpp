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

    static const int gnum = 5; // 默认线程数(文件内可见)

    template <typename T>
    class ThreadPool // 模板化线程池
    {
    private:
        void WakeUpAllThread() // 唤醒所有休眠线程
        {
            {
                LockGuard lockguard(_mutex); // 加锁读休眠数
                if (_sleepernum)             // 有休眠线程才唤醒
                    _cond.Broadcast();
                LOG(LogLevel::INFO) << "唤醒所有休眠线程";
            }
        }

        void WakeUpOne() // 唤醒一个休眠线程
        {
            _cond.Signal();
            LOG(LogLevel::INFO) << "唤醒一个休眠线程";
        }

        // 私有构造: 单例+初始化线程
        ThreadPool(int num = gnum)
            : _num(num), _isrunning(false), _sleepernum(0)
        {
            for (int i = 0; i < num; i++)
            {
                _threads.emplace_back(
                    [this]()
                    {
                        HandlerTask(); // 线程绑定任务处理函数
                    });
            }
        }

        void Start() // 启动所有线程(私有)
        {
            if (_isrunning) // 防重复启动
                return;

            _isrunning = true; // 标记运行状态
            for (auto &thread : _threads)
            {
                thread.Start(); // 启动单个线程
            }
        }

        // 禁用拷贝/赋值
        ThreadPool(const ThreadPool<T> &) = delete;
        ThreadPool<T> &operator=(const ThreadPool<T> &) = delete;

    public:
        // 懒汉单例: 获取唯一实例
        static ThreadPool<T> *GetInstance()
        {
            if (inc == nullptr) // 双重检查: 提升并发效率
            {
                LockGuard lockguard(_lock); // 加锁保护创建过程
                LOG(LogLevel::DEBUG) << "获取单例...";
                if (inc == nullptr)
                {
                    LOG(LogLevel::DEBUG) << "首次使用单例,创建之...";
                    inc = new ThreadPool<T>(); // 创建实例
                    inc->Start();              // 启动线程池
                }
            }
            return inc;
        }

        void Stop() // 终止线程池
        {
            if (!_isrunning) // 已停止则返回
                return;

            _isrunning = false; // 标记停止状态
            WakeUpAllThread();  // 唤醒所有线程退出
        }

        void Join() // 等待所有线程回收
        {
            for (auto &thread : _threads)
            {
                thread.Join();
            }
        }

        void HandlerTask() // 线程任务处理逻辑
        {
            char name[128];
            pthread_getname_np(pthread_self(), name, sizeof(name)); // 获取线程名

            while (true)
            {
                T t;
                {
                    LockGuard lockguard(_mutex);

                    // 循环等待: 防虚假唤醒
                    while (_taskq.empty() && _isrunning)
                    {
                        _sleepernum++;
                        _cond.Wait(_mutex); // 释锁+休眠
                        _sleepernum--;
                    }

                    // 退出条件: 停池+队空
                    if (!_isrunning && _taskq.empty())
                    {
                        LOG(LogLevel::INFO) << name << " 退出了, 线程池退出&&任务队列为空";
                        break;
                    }

                    // 取出任务
                    t = _taskq.front();
                    _taskq.pop();
                }
                t(); // 处理任务(解锁后执行)
            }
        }

        bool Enqueue(const T &in) // 任务入队
        {
            if (_isrunning)
            {
                LockGuard lockguard(_mutex);
                _taskq.push(in); // 任务入队
                // 全休眠则唤醒一个线程
                if (_threads.size() == _sleepernum)
                    WakeUpOne();

                return true;
            }
            return false;
        }

        ~ThreadPool()
        {
        }

    private:
        std::vector<Thread> _threads; // 线程数组
        int _num;                     // 线程数量
        std::queue<T> _taskq;         // 任务队列
        Cond _cond;                   // 条件变量(唤醒/休眠)
        Mutex _mutex;                 // 互斥锁(保护队列)

        bool _isrunning; // 线程池运行状态
        int _sleepernum; // 休眠线程数

        static ThreadPool<T> *inc; // 单例指针
        static Mutex _lock;        // 单例创建锁
    };

    // 静态成员类外初始化
    template <typename T>
    ThreadPool<T> *ThreadPool<T>::inc = nullptr;

    template <typename T>
    Mutex ThreadPool<T>::_lock; // 构造函数初始化
}
