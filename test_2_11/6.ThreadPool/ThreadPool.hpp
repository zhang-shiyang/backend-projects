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
    private:
        void WakeUpAllThread() // 唤醒所有休眠进程
        {
            {
                LockGuard lockguard(_mutex); // 加锁: 避免读取时其他线程修改 _sleepernum
                if (_sleepernum)             // 只有存在休眠线程时才唤醒
                    _cond.Broadcast();
                LOG(LogLevel::INFO) << "唤醒所有休眠线程";
            }
        }

        void WakeUpOne() // 唤醒一个休眠线程
        {
            _cond.Signal();
            LOG(LogLevel::INFO) << "唤醒一个休眠线程";
        }

        ThreadPool(int num = gnum) // 单例模式: 确保只有一个线程池对象, 外部无法创建对象, 而在内部自动创建一个
            : _num(num), _isrunning(false), _sleepernum(0)
        {
            for (int i = 0; i < num; i++)
            {
                // 创建num个线程
                // Lambda表达式: 调用当前ThreadPool对象的HandlerTask()
                _threads.emplace_back(
                    [this]()
                    {
                        HandlerTask();
                    });
            }
        }

        // 设置为私有: 把线程池的 “启动控制权” 完全收归类内部
        void Start() // 启动线程池中所有线程
        {
            if (_isrunning) // 线程池如果已运行直接返回
                return;

            _isrunning = true; // 标记线程池状态
            for (auto &thread : _threads)
            {
                thread.Start();
                LOG(LogLevel::INFO) << "start new thread success: " << thread.Name();
            }
        }

        ThreadPool(const ThreadPool<T> &) = delete;               // 禁用拷贝构造
        ThreadPool<T> &operator=(const ThreadPool<T> &) = delete; // 禁用赋值

    public:
        static ThreadPool<T> *GetInstance() // 线程池的实例化(懒汉示单例)
        {
            if (inc == nullptr) // 检查1: 实例已创建则直接返回，提升并发效率
            {
                LockGuard lockguard(_lock); // 加锁: 避免多线程并发创建多个实例
                LOG(LogLevel::DEBUG) << "获取单例...";
                if (inc == nullptr) // 检查2: 避免多线程同时通过第一道检查
                {
                    LOG(LogLevel::DEBUG) << "首次使用单例,创建之...";
                    inc = new ThreadPool<T>(); // 调用私有构造函数创建唯一实例
                    inc->Start();              // 调用私有Start()启动线程池
                }
            }

            return inc;
        }

        void Stop() // 终止线程池
        {
            if (!_isrunning) // 如果线程池已停止，直接返回
                return;

            _isrunning = false;
            WakeUpAllThread(); // 唤醒所有休眠线程
        }

        void Join() // 等待所有线程执行完毕并回收资源
        {
            for (auto &thread : _threads)
            {
                thread.Join();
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
                    // 加锁: 1. 保护共享资源(_taskq/_sleepernum/_isrunning)的线程安全
                    //       2. 配合条件变量Wait()完成"释放锁-唤醒重获取锁"的逻辑
                    LockGuard lockguard(_mutex);

                    // 循环等待: 防止虚假唤醒 + 仅在"队列空且线程池运行"时休眠
                    while (_taskq.empty() && _isrunning)
                    {
                        _sleepernum++;
                        _cond.Wait(_mutex); // 释放锁并休眠，被唤醒后重新获取锁
                        _sleepernum--;
                    }

                    // 退出条件: 线程池停止 + 任务队列为空
                    if (!_isrunning && _taskq.empty())
                    {
                        LOG(LogLevel::INFO) << name << " 退出了, 线程池退出&&任务队列为空";
                        break;
                    }

                    // 一定有任务
                    t = _taskq.front(); // 获取任务, 任务已经是线程私有的了！！！
                    _taskq.pop();
                }
                t(); // 处理任务
            }
        }

        bool Enqueue(const T &in) // 任务入队
        {
            if (_isrunning) 
            {
                {
                    LockGuard lockguard(_mutex);
                    _taskq.push(in);
                }

                // 仅当所有线程都休眠时，唤醒一个线程来处理新任务
                if (_threads.size() == _sleepernum)
                    WakeUpOne();

                return true; 
            }
            return false; // 线程池已停止，入队失败
        }

        ~ThreadPool()
        {
        }

    private:
        std::vector<Thread> _threads; // 线程池线程数组
        int _num;                     // 线程池线程数量
        std::queue<T> _taskq;         // 任务队列
        Cond _cond;                   // 条件变量
        Mutex _mutex;                 // 互斥锁

        bool _isrunning; // 线程池运行状态
        int _sleepernum; // 休眠线程数

        static ThreadPool<T> *inc; // 单例指针: 存储线程池的唯一实例地址
        static Mutex _lock;        // 静态互斥锁: 保护单例指针inc创建
    };

    // 静态成员必须类外初始化
    template <typename T>
    ThreadPool<T> *ThreadPool<T>::inc = nullptr;

    template <typename T>
    Mutex ThreadPool<T>::_lock; // 默认调用Mutex类的默认构造函数进行初始化
}
