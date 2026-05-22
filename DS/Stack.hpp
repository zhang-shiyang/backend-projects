#pragma once
#include<iostream>
#include<vector>
#include<cassert>

template<class T>
class Stack
{
public:
    Stack() = default;

    // 入栈
    void Push(const T& x)
    {
        _v.push_back(x);
    }

    // 出栈
    void Pop()
    {
        assert(!Empty());
        _v.pop_back();
    }

    // 获取栈顶元素
    T& Top()
    {
        assert(!Empty());
        return _v.back();
    }

    // 栈大小
    int Size()
    {
        return _v.size();
    }

    // 判空
    bool Empty()
    {
        return _v.empty();
    }

private:
    std::vector<T> _v; // 动态数组
};