#ifndef _THREAD_H_
#define _THREAD_H_

#include<iostream>
#include<cstring>
#include<functional>

namespace   ThreadModlue
{
    static uint32_t number = 1;

    template<typename T>
    class Thread
    {
        using func_t = std::function<void(T)>;
    private:
        void EnableDetach()  // 标记线程需要分离
        {
            std::cout << "线程被分离了" << std::endl;
            _isdetach = true;
        }

        void EnableRunning() // 标记线程需要运行
        {
            _isrunning = true;
        }

        static void* Routine(void* args) // 类内的成员函数，默认包含this指针
        {
            Thread<T> *self = static_cast<Thread<T> *>(args);
            self->EnableRunning();
            if(self->_isdetach)
                self->Detach();
            self->_func(self->_data); // 回调处理

            return nullptr;
        }
    public:
            Thread(func_t func, T data)
            :_tid(0)
            ,_isdetach(false)
            ,_isrunning(false)
            ,res(nullptr)
            ,_func(func)
            ,_data(data)
            {
                _name = "thread-" + std::to_string(number++);
            }

            void Detach()
            {
                if(_isdetach)
                    return;
                if(_isrunning)
                    pthread_detach(_tid);
                EnableDetach();
            }

            bool Start()
            {
                if(_isrunning)
                    return false;
                int n = pthread_create(&_tid, nullptr, Routine, this);
                if(n==0)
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

            bool Stop()
            {
                if(_isrunning)
                {
                    int n = pthread_cancel(_tid);
                    if(n==0)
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
                if(_isdetach)
                {
                    std::cout << "你的线程已经是分离的了，不能进行join" << std::endl;
                    return;
                }
                int n = pthread_join(_tid, &res);
                if(n==0)
                {
                    std::cout << "join success" << std::endl;
                }
                else 
                {
                    std::cerr << "create thread error: " << strerror(n) << std::endl;
                }
            }

            ~Thread() {}

    private:
        pthread_t _tid;
        std::string _name;
        bool _isdetach;
        bool _isrunning;
        void *res;
        func_t _func;
        T _data;
    };
}



#endif