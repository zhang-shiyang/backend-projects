#pragma once
#include <iostream>
#include <cassert>

template <class T>
class Queue
{
public:
    // 队列节点
    struct QNode
    {
        T _val;
        QNode *_next;

        QNode(const T &x)
            : _val(x),
              _next(nullptr)
        {
        }
    };

public:
    Queue() = default;

    ~Queue()
    {
        Destroy();
    }

    // 销毁
    void Destroy()
    {
        QNode *cur = _head;
        while (cur)
        {
            QNode *next = cur->_next;
            delete cur;
            cur = next;
        }
        _head = _tail = nullptr;
        _size = 0;
    }

    // 队尾入队
    void Push(const T &x)
    {
        QNode *newnode = new QNode(x);

        if (_tail == nullptr)
        {
            _head = _tail = newnode;
        }
        else
        {
            _tail->_next = newnode;
            _tail = newnode;
        }
        _size++;
    }

    // 队头出队
    void Pop()
    {
        assert(_head);

        if (_head->_next == nullptr)
        {
            delete _head;
            _head = _tail = nullptr;
        }
        else
        {
            QNode *next = _head->_next;
            delete _head;
            _head = next;
        }
        _size--;
    }

    // 取队头
    T &Front()
    {
        assert(_head);
        return _head->_val;
    }

    // 取队尾
    T &Back()
    {
        assert(_tail);
        return _tail->_val;
    }

    // 判空
    bool Empty() const
    {
        return _size == 0;
    }

    // 大小
    int Size() const
    {
        return _size;
    }

private:
    QNode *_head = nullptr;
    QNode *_tail = nullptr;
    int _size = 0;
};