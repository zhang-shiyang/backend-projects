#pragma once

#include <iostream>
#include <cstring>
#include <functional>

namespace ThreadModule
{
    static uint32_t number = 1;

    class Thread // 线程封装
    {
        using func_t = std::function<void()>; // 函数包装器

    private:
        void EnableDetach() // 标记线程为 “需要分离” 的状态
        {
            std::cout << "线程被分离了" << std::endl;
            _isdetach = true;
        }

        void EnableRunning() // 标记线程为 “需要运行” 的状态
        {
            _isrunning = true;
        }

        static void *Routine(void *args) // static成员函数没有隐含的this指针
        {
            Thread *self = static_cast<Thread *>(args); // 类型转换
            self->EnableRunning(); // 标记线程为 “需要运行” 的状态
            if (self->_isdetach) // 如果标记为 “需要分离” 的状态，则调用Detach()成员函数
                self->Detach();

            pthread_setname_np(self->_tid, self->_name.c_str()); // 给线程设置自定义名称
            self->_func();                                       // 执行任务

            return nullptr;
        }

    public:
        Thread(func_t func)
            : _tid(0), _isdetach(false), _isrunning(false), res(nullptr), _func(func)
        {
            _name = "thread-" + std::to_string(number++);
        }

        void Detach() // 将线程设置为分离态
        {
            if (_isdetach) // 如果已标记为分离态，直接返回
                return;

            if (_isrunning)  // 仅当线程处于运行状态时，调用系统接口设置分离态
                pthread_detach(_tid);

            _isdetach = true; // 标记为分离状态 
        }

        bool Start() // 创建线程
        {
            if (_isrunning) // 防重复启动：如果线程已标记为运行中，直接返回false
                return false;

            int n = pthread_create(&_tid, nullptr, Routine, this); 
            if (n == 0)
            {
                std::cout << _name << " create success" << std::endl;
                return true; 
            }
            else
            {
                std::cerr << "create thread error: " << strerror(n) << std::endl;
                return false;
            }
        }

        bool Stop() // 终止线程
        {
            if (_isrunning) // 仅当线程标记为运行中时，才尝试终止
            {
                int n = pthread_cancel(_tid);
                if (n == 0)
                {
                    _isrunning = false;
                    std::cout << _name << " stop" << std::endl;
                    return true;
                }
                else
                {
                    std::cerr << "cancel thread error: " << strerror(n) << std::endl;
                    return false;
                }
            }
            return false;
        }

        void Join() // 等待线程终止并回收资源
        {
            if (_isdetach) // 如果线程是分离态，无法join，直接提示并返回
            {
                std::cout << "你的线程已经分离, 不能进行join" << std::endl;
                return;
            }

            int n = pthread_join(_tid, &res);
            if (n == 0)
            {
                std::cout << "join success" << std::endl;
            }
            else
            {
                std::cerr << "join thread error: " << strerror(n) << std::endl;
            }
        }

        std::string Name()
        {
            return _name;
        }
        
        ~Thread() {}

    private:
        pthread_t _tid;    // 线程ID
        std::string _name; // 线程名称
        bool _isdetach;    // 线程是否为分离状态
        bool _isrunning;   // 线程是否正在运行
        void *res;         // 线程执行函数的返回值
        func_t _func;      // 线程要执行的函数指针
    };
}
