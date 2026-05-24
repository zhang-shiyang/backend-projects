#pragma once
#define _CRT_SECURE_NO_WARNINGS 1

#include <iostream>
#include <cstring>
#include <cassert>
#include <algorithm>
using namespace std;

// 模拟实现std::string类
namespace zsy
{
    class string
    {
    public:
        // 迭代器类型重定义
        typedef char *iterator;
        typedef const char *const_iterator;

        iterator begin() { return _str; }
        iterator end() { return _str + _size; }
        const_iterator begin() const { return _str; }
        const_iterator end() const { return _str + _size; }

        // 清空字符串
        void clear()
        {
            _str[0] = '\0';
            _size = 0;
        }

        // 构造函数
        string(const char *str = "")
        {
            _size = strlen(str);
            _capacity = _size;
            _str = new char[_capacity + 1];
            strcpy(_str, str);
        }

        // 交换两个对象数据
        void swap(string &s)
        {
            std::swap(_str, s._str);
            std::swap(_size, s._size);
            std::swap(_capacity, s._capacity);
        }

        // 拷贝构造 现代写法
        string(const string &s)
        {
            string tmp(s._str);
            swap(tmp);
        }

        // 赋值重载 现代写法
        string &operator=(string tmp)
        {
            swap(tmp);
            return *this;
        }

        // 析构函数 释放堆内存
        ~string()
        {
            delete[] _str;
            _str = nullptr;
            _size = _capacity = 0;
        }

        // 获取C风格字符串
        const char *c_str() const { return _str; }
        // 获取有效字符个数
        size_t size() const { return _size; }
        // 获取容量大小
        size_t capacity() const { return _capacity; }

        // 下标访问重载
        char &operator[](size_t pos)
        {
            assert(pos < _size);
            return _str[pos];
        }
        // const对象下标访问
        const char &operator[](size_t pos) const
        {
            assert(pos < _size);
            return _str[pos];
        }

        // 扩容 只开辟空间不缩容
        void reserve(size_t n)
        {
            if (n > _capacity)
            {
                char *tmp = new char[n + 1];
                strcpy(tmp, _str);
                delete[] _str;
                _str = tmp;
                _capacity = n;
            }
        }

        // 尾插单个字符
        void push_back(char ch)
        {
            if (_size == _capacity)
                reserve(_capacity == 0 ? 4 : _capacity * 2);
            _str[_size++] = ch;
            _str[_size] = '\0';
        }

        // 尾插字符串
        void append(const char *str)
        {
            size_t len = strlen(str);
            if (_size + len > _capacity)
                reserve(max(_size + len, _capacity * 2));
            strcpy(_str + _size, str);
            _size += len;
        }

        //+=字符重载
        string &operator+=(char ch)
        {
            push_back(ch);
            return *this;
        }
        //+=字符串重载
        string &operator+=(const char *str)
        {
            append(str);
            return *this;
        }

        // 指定位置插入字符
        void insert(size_t pos, char ch)
        {
            assert(pos <= _size);
            if (_size == _capacity)
                reserve(_capacity == 0 ? 4 : _capacity * 2);
            size_t end = _size + 1;
            while (end > pos)
            {
                _str[end] = _str[end - 1];
                --end;
            }
            _str[pos] = ch;
            ++_size;
        }

        // 指定位置插入字符串
        void insert(size_t pos, const char *str)
        {
            assert(pos <= _size);
            size_t len = strlen(str);
            if (_size + len > _capacity)
                reserve(max(_size + len, _capacity * 2));
            size_t end = _size + len;
            while (end > pos + len - 1)
            {
                _str[end] = _str[end - len];
                --end;
            }
            for (size_t i = 0; i < len; ++i)
                _str[pos + i] = str[i];
            _size += len;
        }

        // 删除指定区间字符
        void erase(size_t pos, size_t len = npos)
        {
            assert(pos < _size);
            if (len >= _size - pos)
            {
                _str[pos] = '\0';
                _size = pos;
            }
            else
            {
                strcpy(_str + pos, _str + pos + len);
                _size -= len;
            }
        }

        // 查找单个字符
        size_t find(char ch, size_t pos = 0) const
        {
            assert(pos < _size);
            for (size_t i = pos; i < _size; ++i)
                if (_str[i] == ch)
                    return i;
            return npos;
        }

        // 查找子串
        size_t find(const char *str, size_t pos = 0) const
        {
            assert(pos < _size);
            const char *ptr = strstr(_str + pos, str);
            return ptr ? ptr - _str : npos;
        }

        // 截取子串
        string substr(size_t pos = 0, size_t len = npos) const
        {
            assert(pos < _size);
            if (len > _size - pos)
                len = _size - pos;
            string sub;
            sub.reserve(len);
            for (size_t i = 0; i < len; ++i)
                sub += _str[pos + i];
            return sub;
        }

    private:
        char *_str = nullptr;          // 字符数组指针
        size_t _size = 0;              // 有效字符数
        size_t _capacity = 0;          // 内存容量
        static const size_t npos = -1; // 查找失败标记
    };

    // 相等比较
    inline bool operator==(const string &s1, const string &s2)
    {
        return strcmp(s1.c_str(), s2.c_str()) == 0;
    }
    // 小于比较
    inline bool operator<(const string &s1, const string &s2)
    {
        return strcmp(s1.c_str(), s2.c_str()) < 0;
    }
    inline bool operator<=(const string &s1, const string &s2)
    {
        return s1 < s2 || s1 == s2;
    }
    inline bool operator>(const string &s1, const string &s2)
    {
        return !(s1 <= s2);
    }
    inline bool operator>=(const string &s1, const string &s2)
    {
        return !(s1 < s2);
    }
    inline bool operator!=(const string &s1, const string &s2)
    {
        return !(s1 == s2);
    }

    // 流输出重载
    inline ostream &operator<<(ostream &out, const string &s)
    {
        for (auto ch : s)
            out << ch;
        return out;
    }
    // 流输入重载
    inline istream &operator>>(istream &in, string &s)
    {
        s.clear();
        const int N = 256;
        char buff[N] = {0};
        int i = 0;
        char ch;
        // 读取空格换行以外字符
        while ((ch = in.get()) != ' ' && ch != '\n')
        {
            buff[i++] = ch;
            if (i == N - 1)
            {
                buff[i] = '\0';
                s += buff;
                i = 0;
            }
        }
        if (i > 0)
        {
            buff[i] = '\0';
            s += buff;
        }
        return in;
    }
}