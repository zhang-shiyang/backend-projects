#pragma once

#include <iostream>
#include <queue>
#include <pthread.h>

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
        pthread_mutex_init(&_mutex, nullptr);
        pthread_cond_init(&_full_cond, nullptr);
        pthread_cond_init(&_empty_cond, nullptr);
    }

    void Equeue(const T &in) // 生产者生产数据
    {
        pthread_mutex_lock(&_mutex); // 生产者调用
        while (isFull())             // 数据满了
        {
            _psleep_num++;
            std::cout << "生产者进行休眠了, _psleep_num: " << _psleep_num << std::endl;
            pthread_cond_wait(&_full_cond, &_mutex); // 释放锁并阻塞等待唤醒,被唤醒后竞争重新获得锁
            _psleep_num--;
        }

        _q.push(in);

        if (_csleep_num > 0)
        {
            pthread_cond_signal(&_empty_cond);
            std::cout << "唤醒消费者..." << std::endl;
        }
        pthread_mutex_unlock(&_mutex);
    }

    T Pop() // 消费者消费数据
    {
        pthread_mutex_lock(&_mutex); // 消费者调用
        while (isEmpty())            // 数据为空
        {
            _csleep_num++;
            std::cout << "消费者进行休眠了, _csleep_num: " << _csleep_num << std::endl;
            pthread_cond_wait(&_empty_cond, &_mutex);
            _csleep_num--;
        }

        T data = _q.front();
        _q.pop();

        if (_psleep_num > 0)
        {
            pthread_cond_signal(&_full_cond);
            std::cout << "唤醒生产者..." << std::endl;
        }

        pthread_mutex_unlock(&_mutex);

        return data;
    }

    ~BlockQueue()
    {
        pthread_mutex_destroy(&_mutex);
        pthread_cond_destroy(&_full_cond);
        pthread_cond_destroy(&_empty_cond);
    }

private:
    std::queue<T> _q; // 临界资源
    int _cap;         // 临界资源容量
    int _csleep_num;  // 消费者休眠的个数
    int _psleep_num;  // 生产者休眠的个数

    pthread_mutex_t _mutex;
    pthread_cond_t _full_cond;
    pthread_cond_t _empty_cond;
};

// 重点1：pthread_cond_wait调用成功，挂起当前线程之前，要先自动释放锁！！
// 重点2：当线程被唤醒的时候，默认就在临界区内唤醒！要从pthread_cond_wait
// 成功返回，需要当前线程，重新申请_mutex锁！！！
// 重点3：如果我被唤醒，但是申请锁失败了？？我就会在锁上阻塞等待！！！