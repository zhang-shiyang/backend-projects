#pragma once

#include <iostream>
#include <cassert>

// 模板类顺序表
template <class T>
class SeqList
{
public:
    SeqList()
        : _arr(nullptr),
          _size(0),
          _capacity(0)
    {
    }

    ~SeqList()
    {
        delete[] _arr;
        _arr = nullptr;
        _size = _capacity = 0;
    }

    // 尾插
    void PushBack(const T &x)
    {
        CheckCapacity();
        _arr[_size++] = x;
    }

    // 头插
    void PushFront(const T &x)
    {
        CheckCapacity();
        for (int i = _size; i > 0; --i)
        {
            _arr[i] = _arr[i - 1];
        }
        _arr[0] = x;
        ++_size;
    }

    // 尾删
    void PopBack()
    {
        assert(_size > 0);
        --_size;
    }

    // 头删
    void PopFront()
    {
        assert(_size > 0);
        for (int i = 0; i < _size - 1; ++i)
        {
            _arr[i] = _arr[i + 1];
        }
        --_size;
    }

    // 指定位置插入
    void Insert(int pos, const T &x)
    {
        assert(pos >= 0 && pos <= _size);
        CheckCapacity();

        for (int i = _size; i > pos; --i)
        {
            _arr[i] = _arr[i - 1];
        }
        _arr[pos] = x;
        ++_size;
    }

    // 删除指定位置
    void Erase(int pos)
    {
        assert(pos >= 0 && pos < _size);
        for (int i = pos; i < _size - 1; ++i)
        {
            _arr[i] = _arr[i + 1];
        }
        --_size;
    }

    // 打印
    void Print() const
    {
        for (int i = 0; i < _size; ++i)
        {
            std::cout << _arr[i] << " ";
        }
        std::cout << std::endl;
    }

    // 获取元素个数
    int Size() const
    {
        return _size;
    }

    // 重载[], 可以像数组一样访问
    T& operator[](int pos)
    {
        assert(pos >= 0 && pos < _size);
        return _arr[pos];
    }

private:
    // 扩容
    void CheckCapacity()
    {
        if (_size == _capacity)
        {
            int newCap = _capacity == 0 ? 4 : _capacity * 2;
            T *tmp = new T[newCap];

            // 拷贝数据
            for (int i = 0; i < _size; ++i)
            {
                tmp[i] = _arr[i];
            }

            delete[] _arr;
            _arr = tmp;
            _capacity = newCap;
        }
    }

    T *_arr = nullptr;
    int _size = 0;
    int _capacity = 0;
};
