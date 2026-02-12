#pragma once

#include <iostream>
#include <queue>
#include "Mutex.hpp"
#include "Cond.hpp"
using namespace MutexModule;
using namespace CondModule;

const int defaultcap = 5;

template <typename T>
class BlockQueue
{
private:
    bool isFull() { return _q.size() >= _cap; }
    bool isEmpty() { return _q.empty(); }

public:
    BlockQueue(int cap = defaultcap)
        : _cap(cap), _csleep_num(0), _psleep_num(0)
    {
    }

    void Equeue(const T &in) // 生产者生产数据
    {
        {
            LockGuard lockguard(_mutex); // 生产者调用

            while (isFull()) // 数据满了
            {
                _psleep_num++;
                std::cout << "生产者进行休眠了, _psleep_num: " << _psleep_num << std::endl;
                _full_cond.Wait(_mutex); // 释放锁并阻塞等待唤醒,被唤醒后竞争重新获得锁
                _psleep_num--;
            }

            // 队列一定有空间
            _q.push(in);

            if (_csleep_num > 0)
            {
                _empty_cond.Signal();
                std::cout << "唤醒消费者..." << std::endl;
            }
        }
    }

    T Pop() // 消费者消费数据
    {
        T data;
        {
            LockGuard lockguard(_mutex); // 消费者调用
            while (isEmpty())            // 数据为空
            {
                _csleep_num++;
                std::cout << "消费者进行休眠了, _csleep_num: " << _csleep_num << std::endl;
                _empty_cond.Wait(_mutex);
                _csleep_num--;
            }

            // 队列一定有数据
            data = _q.front();
            _q.pop();

            if (_psleep_num > 0)
            {
                _full_cond.Signal();
                std::cout << "唤醒生产者..." << std::endl;
            }
        }
        return data;
    }

    ~BlockQueue()
    {
    }

private:
    std::queue<T> _q; // 临界资源
    int _cap;         // 临界资源容量
    int _csleep_num;  // 消费者休眠的个数
    int _psleep_num;  // 生产者休眠的个数

    Mutex _mutex;
    Cond _full_cond;
    Cond _empty_cond;
};
