// #pragma once

// #include <iostream>
// #include <string.h>
// #include <functional>
// #include <pthread.h>

// namespace ThreadModule
// {
//     // 线程编号，用于自动生成线程名
//     static uint32_t number = 1;

//     // 模板类, 支持给线程传递任意类型数据
//     template <typename T>
//     class Thread
//     {
//         // 线程要执行的函数类型: 接收一个T类型参数
//         using func_t = std::function<void(T)>;

//     private:
//         // 标记线程需要分离
//         void EnableDetach()
//         {
//             std::cout << "线程被分离了" << std::endl;
//             _isdetach = true;
//         }

//         // 标记线程正在运行
//         void EnableRunning()
//         {
//             _isrunning = true;
//         }

//         // 线程入口函数(必须static, 清除this指针)
//         static void *Routine(void *args)
//         {
//             // 将参数转回当前Thread对象
//             Thread<T> *self = static_cast<Thread<T> *>(args);
//             self->EnableRunning();

//             // 如果设置了分离,则在线程启动后执行分离
//             if (self->_isdetach)
//                 self->Detach();

//             // 设置线程名称(调试用)
//             pthread_setname_np(self->_tid, self->_name.c_str());

//             // 执行线程函数, 并传入数据
//             self->_func(self->_data);

//             return nullptr;
//         }

//     public:
//         // 构造: 传入线程函数+要传递的数据
//         Thread(func_t func)
//             : _tid(0),
//               _isdetach(false),
//               _isrunning(false),
//               res(nullptr),
//               _func(func),
//               _data(data)
//         {
//             // 自动生成线程名
//             _name = "thread-" + std::to_string(number++);
//         }

//         // 分离线程(系统自动回收资源)
//         void Detach()
//         {
//             if (_isdetach)
//                 return;

//             if (_isrunning)
//                 pthread_detach(_tid);

//             _isdetach = true;
//         }

//         // 创建并启动线程
//         bool Start()
//         {
//             if (_isrunning)
//                 return false;

//             // 创建线程: 传入ID、属性、入口函数、参数(this)
//             int n = pthread_create(&_tid, nullptr, Routine, this);
//             if (n == 0)
//             {
//                 std::cout << _name << " create success" << std::endl;
//                 return true;
//             }
//             else
//             {
//                 std::cerr << "create error: " << strerror(n) << std::endl;
//                 return false;
//             }
//         }

//         // 取消线程(终止线程)
//         bool Stop()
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
//                     std::cerr << "cancel error: " << strerror(n) << std::endl;
//                     return false;
//                 }
//             }
//             return false;
//         }

//         // 等待线程结束(回收资源,不能与detach同时用)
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
//                 std::cerr << "join error: " << strerror(n) << std::endl;
//             }
//         }

//         // 获取线程名字
//         std::string Name()
//         {
//             return _name;
//         }

//         ~Thread() {}

//     private:
//         pthread_t _tid;    // 线程ID(pthread库级别)
//         std::string _name; // 线程名字
//         bool _isdetach;    // 是否分离
//         bool _isrunning;   // 是否正在运行
//         void *res;         // 线程退出返回值
//         func_t _func;      // 线程要执行的回调函数
//         T _data;           // 传递给线程的数据
//     };
// }

#pragma once

#include <iostream>
#include <string.h>
#include <functional>
#include <pthread.h>

namespace ThreadModule
{
    // 线程编号，用于自动生成线程名
    static uint32_t number = 1;

    class Thread
    {
        // 线程要执行的函数类型(无参无返回值)
        using func_t = std::function<void()>;

    private:
        // 标记线程需要分离
        void EnableDetach()
        {
            std::cout << "线程被分离了" << std::endl;
            _isdetach = true;
        }

        // 标记线程正在运行
        void EnableRunning()
        {
            _isrunning = true;
        }

        // 线程入口函数(必须static, 清除this指针)
        static void *Routine(void *args)
        {
            // 将参数转回当前Thread对象
            Thread *self = static_cast<Thread *>(args);
            self->EnableRunning();

            // 如果设置了分离,则在线程启动后执行分离
            if (self->_isdetach)
                self->Detach();

            // 设置线程名称(调试用)
            pthread_setname_np(self->_tid, self->_name.c_str());

            // 执行用户传入的业务函数
            self->_func();

            return nullptr;
        }

    public:
        // 构造: 传入线程要执行的函数, 自动生成线程名
        Thread(func_t func)
            : _tid(0),
              _isdetach(false),
              _isrunning(false),
              res(nullptr),
              _func(func)
        {
            _name = "thread-" + std::to_string(number++);
        }

        // 分离线程(系统自动回收资源)
        void Detach()
        {
            if (_isdetach)
                return;

            if (_isrunning)
                pthread_detach(_tid);

            _isdetach = true;
        }

        // 创建并启动线程
        bool Start()
        {
            if (_isrunning)
                return false;

            // 创建线程: 传入ID、属性、入口函数、参数(this)
            int n = pthread_create(&_tid, nullptr, Routine, this);
            if (n == 0)
            {
                std::cout << _name << " create success" << std::endl;
                return true;
            }
            else
            {
                std::cerr << "create error: " << strerror(n) << std::endl;
                return false;
            }
        }

        // 取消线程(终止线程)
        bool Stop()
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
                    std::cerr << "cancel error: " << strerror(n) << std::endl;
                    return false;
                }
            }
            return false;
        }

        // 等待线程结束(回收资源,不能与detach同时用)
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
                std::cerr << "join error: " << strerror(n) << std::endl;
            }
        }

        // 获取线程名字
        std::string Name()
        {
            return _name;
        }

        ~Thread() {}

    private:
        pthread_t _tid;    // 线程ID(pthread库级别)
        std::string _name; // 线程名字
        bool _isdetach;    // 是否分离
        bool _isrunning;   // 是否正在运行
        void *res;         // 线程退出返回值
        func_t _func;      // 线程要执行的回调函数
    };
}