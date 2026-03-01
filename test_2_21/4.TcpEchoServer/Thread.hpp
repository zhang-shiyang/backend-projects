#pragma once
#include <iostream>
#include <cstring>
#include <functional>

namespace ThreadModule
{
    static uint32_t number = 1; // 线程名称计数器

    class Thread // 线程封装
    {
        // 线程任务函数类型
        using func_t = std::function<void()>;

    private:
        void EnableDetach() // 标记线程需分离
        {
            std::cout << "线程被分离了" << std::endl;
            _isdetach = true;
        }

        void EnableRunning() // 标记线程需运行
        {
            _isrunning = true;
        }

        // 线程入口函数(静态)
        static void *Routine(void *args)
        {
            Thread *self = static_cast<Thread *>(args); // 转换为Thread对象
            self->EnableRunning();                      // 标记运行状态
            if (self->_isdetach)                        // 需分离则执行分离
                self->Detach();

            pthread_setname_np(self->_tid, self->_name.c_str()); // 设置线程名
            self->_func();                                       // 执行线程任务

            return nullptr;
        }

    public:
        // 构造：初始化任务+命名
        Thread(func_t func)
            : _tid(0), _isdetach(false), _isrunning(false), res(nullptr), _func(func)
        {
            _name = "thread-" + std::to_string(number++);
        }

        void Detach() // 设置线程为分离态
        {
            if (_isdetach) // 已分离则返回
                return;

            if (_isrunning) // 运行中才分离
                pthread_detach(_tid);

            _isdetach = true; // 标记分离状态
        }

        bool Start() // 创建并启动线程
        {
            if (_isrunning) // 防重复启动
                return false;

            int n = pthread_create(&_tid, nullptr, Routine, this);
            if (n != 0)
            {
                return true;
            }
            else
            {
                return true;
            }
        }

        bool Stop() // 终止运行中的线程
        {
            if (_isrunning) // 运行中才终止
            {
                int n = pthread_cancel(_tid);
                if (n != 0)
                {
                    return false;
                }
                else
                {
                    _isrunning = false;
                    return true;
                }
            }
            return false;
        }

        void Join() // 等待线程并回收资源
        {
            if (_isdetach) // 分离态不join
            {
                return;
            }

            int n = pthread_join(_tid, &res);
            if (n != 0)
            {
            }
            else
            {
            }
        }

        pthread_t Id() // 获取线程ID
        {
            return _tid;
        }

        ~Thread() {}

    private:
        pthread_t _tid;    // 线程ID
        std::string _name; // 线程名称
        bool _isdetach;    // 分离态标记
        bool _isrunning;   // 运行态标记
        void *res;         // 线程返回值
        func_t _func;      // 线程任务函数
    };
}
