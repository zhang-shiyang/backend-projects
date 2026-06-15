// #ifndef _THREAD_H_
// #define _THREAD_H_

// #include<iostream>
// #include<cstring>
// #include<functional>

// namespace   ThreadModlue
// {
//     static uint32_t number = 1;

//     class Thread
//     {
//         using func_t = std::function<void()>;
//     private:
//         void EnableDetach()  // 标记线程需要分离
//         {
//             std::cout << "线程被分离了" << std::endl;
//             _isdetach = true;
//         }

//         void EnableRunning() // 标记线程需要运行
//         {
//             _isrunning = true;
//         }

//         static void* Routine(void* args) // 类内的成员函数，默认包含this指针
//         {
//             Thread *self = static_cast<Thread *>(args);
//             self->EnableRunning();
//             if(self->_isdetach)
//                 self->Detach();
//             pthread_setname_np(self->_tid, self->_name.c_str()); // 给线程设置名称
//             self->_func(); // 回调处理

//             return nullptr;
//         }
//     public:
//             Thread(func_t func)
//             :_tid(0)
//             ,_isdetach(false)
//             ,_isrunning(false)
//             ,res(nullptr)
//             ,_func(func)
//             {
//                 _name = "thread-" + std::to_string(number++);
//             }

//             void Detach()
//             {
//                 if(_isdetach)
//                     return;
//                 if(_isrunning)
//                     pthread_detach(_tid);
//                 EnableDetach();
//             }

//             bool Start()
//             {
//                 if(_isrunning)
//                     return false;
//                 int n = pthread_create(&_tid, nullptr, Routine, this);
//                 if(n==0)
//                 {
//                     std::cout << _name << " create success" << std::endl;
//                     return true;
//                 }
//                 else
//                 {
//                     std::cerr << "create thread error: " << strerror(n) << std::endl;
//                     return false;
//                 }
//             }

//             bool Stop()
//             {
//                 if(_isrunning)
//                 {
//                     int n = pthread_cancel(_tid);
//                     if(n==0)
//                     {
//                         _isrunning = false;
//                         std::cout << _name << " stop" << std::endl;
//                         return true;
//                     }
//                     else
//                     {
//                         std::cerr << "create thread error: " << strerror(n) << std::endl;
//                         return false;
//                     }
//                 }
//                 return false;
//             }

//             void Join()
//             {
//                 if(_isdetach)
//                 {
//                     std::cout << "你的线程已经是分离的了，不能进行join" << std::endl;
//                     return;
//                 }
//                 int n = pthread_join(_tid, &res);
//                 if(n==0)
//                 {
//                     std::cout << "join success" << std::endl;
//                 }
//                 else
//                 {
//                     std::cerr << "create thread error: " << strerror(n) << std::endl;
//                 }
//             }

//             ~Thread() {}

//     private:
//         pthread_t _tid;
//         std::string _name;
//         bool _isdetach;
//         bool _isrunning;
//         void *res;
//         func_t _func;
//     };
// }

// #endif

// #pragma once

// #include <iostream>
// #include <string.h>
// #include <functional>
// #include <pthread.h>

// namespace ThreadModule
// {
//     static uint32_t number = 1;

//     class Thread
//     {
//         using func_t = std::function<void()>; // 函数包装器

//     private:
//         void EnableDetach() // 标记线程"需要分离"
//         {
//             std::cout << "线程被分离了" << std::endl;
//             _isdetach = true;
//         }

//         void EnableRunning() // 标记线程"需要运行"
//         {
//             _isrunning = true;
//         }

//         static void *Routine(void *args) // static: 消除 this 指针
//         {
//             Thread *self = static_cast<Thread *>(args);
//             self->EnableRunning();  // 标记线程为运行状态
//             if (self->_isdetach)  // 若标记为分离态，则执行分离操作
//                 self->Detach();

//             pthread_setname_np(self->_tid, self->_name.c_str()); // 给线程设置名称
//             self->_func();                                       // 执行任务

//             return nullptr;
//         }

//     public:
//         Thread(func_t func)
//             : _tid(0), _isdetach(false), _isrunning(false), res(nullptr), _func(func)
//         {
//             _name = "thread-" + std::to_string(number++);
//         }

//         void Detach()
//         {
//             if (_isdetach)
//                 return;

//             if (_isrunning)
//                 pthread_detach(_tid);

//             _isdetach = true;
//         }

//         bool Start() // 创建线程
//         {
//             if (_isrunning)
//                 return false;

//             int n = pthread_create(&_tid, nullptr, Routine, this);
//             if (n == 0)
//             {
//                 std::cout << _name << " create success" << std::endl;
//                 return true;
//             }
//             else
//             {
//                 std::cerr << "create thread error: " << strerror(n) << std::endl;
//                 return false;
//             }
//         }

//         bool Stop() // 终止线程
//         {
//             if (_isrunning)
//             {
//                 int n = pthread_cancel(_tid);
//                 if (n == 0)
//                 {
//                     _isrunning = false;
//                     std::cout << _name << " stop" << std::endl;
//                     return true;
//                 }
//                 else
//                 {
//                     std::cerr << "cancel thread error: " << strerror(n) << std::endl;
//                     return false;
//                 }
//             }
//             return false;
//         }

//         void Join()
//         {
//             if (_isdetach)
//             {
//                 std::cout << "你的线程已经分离, 不能进行join" << std::endl;
//                 return;
//             }

//             int n = pthread_join(_tid, &res);
//             if (n == 0)
//             {
//                 std::cout << "join success" << std::endl;
//             }
//             else
//             {
//                 std::cerr << "join thread error: " << strerror(n) << std::endl;
//             }
//         }

//         std::string Name()
//         {
//             return _name;
//         }

//         ~Thread() {}

//     private:
//         pthread_t _tid;    // 线程ID
//         std::string _name; // 线程名称
//         bool _isdetach;    // 分离状态
//         bool _isrunning;   // 运行状态
//         void *res;         // 接收线程退出状态
//         func_t _func;      // 函数指针
//     };
// }

#pragma once

#include <iostream>
#include <string.h>
#include <functional>
#include <pthread.h>

namespace ThreadModule
{
    static uint32_t number = 1;

    template <typename T>
    class Thread
    {
        using func_t = std::function<void(T)>; // 函数包装器

    private:
        void EnableDetach() // 标记线程"需要分离"
        {
            std::cout << "线程被分离了" << std::endl;
            _isdetach = true;
        }

        void EnableRunning() // 标记线程"需要运行"
        {
            _isrunning = true;
        }

        static void *Routine(void *args) // static: 消除 this 指针
        {
            Thread<T> *self = static_cast<Thread<T> *>(args);
            self->EnableRunning(); // 标记线程为运行状态
            if (self->_isdetach)   // 若标记为分离态，则执行分离操作
                self->Detach();

            pthread_setname_np(self->_tid, self->_name.c_str()); // 给线程设置名称
            self->_func(self->_data);                                       // 执行任务

            return nullptr;
        }

    public:
        Thread(func_t func, T data)
            : _tid(0), _isdetach(false), _isrunning(false), res(nullptr), _func(func), _data(data)
        {
            _name = "thread-" + std::to_string(number++);
        }

        void Detach()
        {
            if (_isdetach)
                return;

            if (_isrunning)
                pthread_detach(_tid);

            _isdetach = true;
        }

        bool Start() // 创建线程
        {
            if (_isrunning)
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
            if (_isrunning)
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

        void Join()
        {
            if (_isdetach)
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
        bool _isdetach;    // 分离状态
        bool _isrunning;   // 运行状态
        void *res;         // 接收线程退出状态
        func_t _func;      // 函数指针
        T _data;           // 泛型数据
    };
}