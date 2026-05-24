#pragma once
#include <iostream>
#include <assert.h>
#include <algorithm>
#include <list>
using namespace std;

namespace zsy
{
    // 模拟实现 STL vector
    template <class T>
    class vector
    {
    public:
        // 迭代器定义
        typedef T *iterator;
        typedef const T *const_iterator;

        // 默认构造
        vector() = default;

        // 用 n 个 val 初始化
        vector(size_t n, const T &val = T())
        {
            reserve(n);
            for (size_t i = 0; i < n; ++i)
                push_back(val);
        }

        vector(int n, const T &val = T())
        {
            reserve(n);
            for (int i = 0; i < n; ++i)
                push_back(val);
        }

        // 迭代器区间构造
        template <class InputIterator>
        vector(InputIterator first, InputIterator last)
        {
            while (first != last)
            {
                push_back(*first);
                ++first;
            }
        }

        // 拷贝构造（深拷贝）
        vector(const vector<T> &v)
        {
            reserve(v.size());
            for (auto &e : v)
                push_back(e);
        }

        // 析构函数
        ~vector()
        {
            delete[] _start;
            _start = _finish = _end_of_storage = nullptr;
        }

        // 交换两个 vector
        void swap(vector<T> &v)
        {
            std::swap(_start, v._start);
            std::swap(_finish, v._finish);
            std::swap(_end_of_storage, v._end_of_storage);
        }

        // 赋值重载（现代写法）
        vector<T> &operator=(vector<T> v)
        {
            swap(v);
            return *this;
        }

        // 清空数据
        void clear()
        {
            _finish = _start;
        }

        // 迭代器
        iterator begin() { return _start; }
        iterator end() { return _finish; }
        const_iterator begin() const { return _start; }
        const_iterator end() const { return _finish; }

        // 容量大小
        size_t size() const { return _finish - _start; }
        size_t capacity() const { return _end_of_storage - _start; }
        bool empty() const { return _start == _finish; }

        // 扩容：开辟空间，不初始化
        void reserve(size_t n)
        {
            if (n > capacity())
            {
                size_t old_size = size();
                T *tmp = new T[n];

                // 拷贝元素（避免 memcpy 浅拷贝问题）
                for (size_t i = 0; i < old_size; ++i)
                    tmp[i] = _start[i];

                delete[] _start;
                _start = tmp;
                _finish = tmp + old_size;
                _end_of_storage = tmp + n;
            }
        }

        // 调整大小：多删少补
        void resize(size_t n, T val = T())
        {
            if (n < size())
                _finish = _start + n;
            else
            {
                reserve(n);
                while (_finish < _start + n)
                {
                    *_finish = val;
                    ++_finish;
                }
            }
        }

        // 尾插
        void push_back(const T &x)
        {
            if (_finish == _end_of_storage)
                reserve(capacity() == 0 ? 4 : 2 * capacity());

            *_finish = x;
            ++_finish;
        }

        // 尾删
        void pop_back()
        {
            assert(!empty());
            --_finish;
        }

        // 指定位置插入
        iterator insert(iterator pos, const T &x)
        {
            assert(pos >= begin() && pos <= end());

            // 扩容会导致迭代器失效，先记录偏移量
            size_t len = pos - _start;

            if (_finish == _end_of_storage)
                reserve(capacity() == 0 ? 4 : 2 * capacity());

            // 更新 pos
            pos = _start + len;

            // 数据后移
            iterator end = _finish - 1;
            while (end >= pos)
            {
                *(end + 1) = *end;
                --end;
            }

            *pos = x;
            ++_finish;
            return pos;
        }

        // 删除指定位置
        iterator erase(iterator pos)
        {
            assert(pos >= begin() && pos < end());

            iterator it = pos + 1;
            while (it != end())
            {
                *(it - 1) = *it;
                ++it;
            }

            --_finish;
            return pos;
        }

        // 下标访问
        T &operator[](size_t i)
        {
            assert(i < size());
            return _start[i];
        }

        const T &operator[](size_t i) const
        {
            assert(i < size());
            return _start[i];
        }

    private:
        iterator _start = nullptr;          // 起始
        iterator _finish = nullptr;         // 有效数据尾
        iterator _end_of_storage = nullptr; // 容量尾
    };

    // 打印 vector
    template <class T>
    void print_vector(const vector<T> &v)
    {
        for (auto &e : v)
            cout << e << " ";
        cout << endl;
    }

    // 通用打印任意容器
    template <class Container>
    void print_container(const Container &v)
    {
        for (auto &e : v)
            cout << e << " ";
        cout << endl;
    }
}