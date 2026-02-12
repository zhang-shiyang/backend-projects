#pragma once

#include"Mutex.hpp"
#include"Sem.hpp"
#include <iostream>
#include<vector>

using namespace MutexModule;
using namespace SemModule;

static const int gcap = 1; // static: 全局变量仅当前文件可见

template<typename T>
class RingQueue
{
public:
    RingQueue(int cap = gcap)
    :_cap(cap)
    ,_rq(cap)
    ,_blank_sem(cap)
    ,_p_step(0)
    ,_data_sem(0)
    ,_c_step(0)
    {}

    void Equeue(const T& in) // 生产者生产数据
    {
        _blank_sem.P(); // 空位-1 (申请信号量)
        {
            LockGuard lockguard(_pmutex);
            _rq[_p_step] = in; // 生产
            ++_p_step;
            _p_step %= _cap; // 维持环形特性
        }
        _data_sem.V(); // 数据+1
    }

    void Pop(T* out) // 消费者消费数据
    {
        _data_sem.P(); // 数据-1
        {
            LockGuard lockguard(_cmutex);
            *out = _rq[_c_step]; // 消费
            ++_c_step;
            _c_step %= _cap;
        }
        _blank_sem.V(); // 空位+1
    }

private:
    std::vector<T> _rq;
    int _cap;

    Sem _blank_sem; // 空的位置
    int _p_step; // 生产者下标

    Sem _data_sem; // 有数据的位置
    int _c_step; // 消费者下标

    Mutex _cmutex; // 维护多生产多消费，两把锁
    Mutex _pmutex;
};