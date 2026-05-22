#pragma once
#include <iostream>
#include <vector>
#include <cassert>

template <class T>
class Heap
{
private:
    // 交换
    static void Swap(T &x, T &y)
    {
        T tmp = std::move(x);
        x = std::move(y);
        y = std::move(tmp);
    }

    // 向上调整(小根堆) 插入
    void AdjustUp(int child)
    {
        int parent = (child - 1) / 2;
        while (child > 0)
        {
            if (_v[child] < _v[parent])
            {
                Swap(_v[child], _v[parent]);
                child = parent;
                parent = (child - 1) / 2;
            }
            else
            {
                break;
            }
        }
    }

    // 向下调整(小根堆) 删除
    void AdjustDown(int n, int parent)
    {
        int child = parent * 2 + 1;
        while (child < n)
        {
            // 找出较小孩子
            if (child + 1 < n && _v[child + 1] < _v[child])
                ++child;

            if (_v[child] < _v[parent])
            {
                Swap(_v[child], _v[parent]);
                parent = child;
                child = parent * 2 + 1;
            }
            else
            {
                break;
            }
        }
    }

    // 向下调整(大根堆) 堆排序
    static void AdjustDown(T *a, int n, int parent)
    {
        int child = parent * 2 + 1; // 左孩子

        while (child < n)
        {
            // 找出较大的孩子
            if (child + 1 < n && a[child + 1] > a[child])
                ++child;

            if (a[child] > a[parent])
            {
                Swap(a[child], a[parent]);
                parent = child;
                child = parent * 2 + 1;
            }
            else
            {
                break;
            }
        }
    }

public:
    Heap() = default;

    // 插入
    void Push(const T &x)
    {
        _v.push_back(x);
        AdjustUp(_v.size() - 1);
    }

    // 删除堆顶
    void Pop()
    {
        assert(!_v.empty());
        Swap(_v[0], _v.back());
        _v.pop_back();
        AdjustDown(_v.size(), 0);
    }

    // 取堆顶
    T &Top()
    {
        assert(!_v.empty());
        return _v[0];
    }

    // 判空
    bool Empty() const
    {
        return _v.empty();
    }

    // 大小
    int Size() const
    {
        return _v.size();
    }

    // 堆排序
    static void HeapSort(T *a, int n)
    {
        if (a == nullptr || n <= 1)
            return;

        // 1. 建大根堆
        for (int i = (n - 2) / 2; i >= 0; --i)
        {
            AdjustDown(a, n, i);
        }

        // 2. 排序
        int end = n - 1;
        while (end > 0)
        {
            Swap(a[0], a[end]);
            AdjustDown(a, end, 0);
            --end;
        }
    }

    // Top-K：求数组中前 K 个最大的数
    void TopK(T *a, int n, int k)
    {
        assert(a != nullptr);
        assert(k > 0 && k <= n);

        // 1. 用前 K 个建小根堆
        for (int i = (k - 2) / 2; i >= 0; --i)
            AdjustDown(a, k, i);

        // 2. 剩下的 n-k 个元素比较替换
        for (int i = k; i < n; ++i)
        {
            if (a[i] > a[0])
            {
                Swap(a[i], a[0]);
                AdjustDown(a, k, 0);
            }
        }

        // 3. 打印 Top-K
        std::cout << "Top-" << k << " 最大元素：";
        for (int i = 0; i < k; ++i)
        {
            std::cout << a[i] << " ";
        }
        std::cout << std::endl;
    }

private:
    std::vector<T> _v;
};