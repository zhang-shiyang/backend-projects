#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <algorithm>
#include <stack>

void PrintArray(int *a, int n)
{
    for (int i = 0; i < n; i++)
    {
        printf("%d ", a[i]);
    }
    printf("\n");
}

void Swap(int &a, int &b)
{
    int tmp = std::move(a);
    a = std::move(b);
    b = std::move(tmp);
}

// 一趟快排
int PartSort(int *a, int left, int right)
{
    int keyi = left; // 选最左为基准
    int begin = left;
    int end = right;

    while (begin < end)
    {
        // 右边找 小于基准 的数
        while (begin < end && a[end] >= a[keyi])
            --end;

        // 左边找 大于基准 的数
        while (begin < end && a[begin] <= a[keyi])
            ++begin;

        Swap(a[begin], a[end]);
    }

    // 基准值归位
    Swap(a[keyi], a[begin]);
    return begin;
}

// 快速排序（递归）
void QuickSort(int *a, int left, int right)
{
    if (left >= right)
        return;

    // 一趟划分，基准就位
    int keyi = PartSort(a, left, right);

    // 递归左右
    QuickSort(a, left, keyi - 1);
    QuickSort(a, keyi + 1, right);
}

// 归并排序
void MergeSort(int *a, int n)
{
    if (n <= 1)
        return;

    int *tmp = new int[n];

    // 1. 拆分
    int mid = n / 2;
    MergeSort(a, mid);           // 左半边
    MergeSort(a + mid, n - mid); // 右半边

    // 2. 合并两个有序数组
    int i = 0;
    int b1 = 0, e1 = mid - 1;
    int b2 = mid, e2 = n - 1;

    while (b1 <= e1 && b2 <= e2)
    {
        if (a[b1] < a[b2])
            tmp[i++] = a[b1++];
        else
            tmp[i++] = a[b2++];
    }

    // 处理剩下的
    while (b1 <= e1)
        tmp[i++] = a[b1++];
    while (b2 <= e2)
        tmp[i++] = a[b2++];

    // 3. 拷贝到原数组
    memcpy(a, tmp, n * sizeof(int));
}

// 插入排序：依次将元素插入前面有序区间
void InsertSort(int *a, int n)
{
    // 控制插入次数
    for (int i = 0; i < n - 1; i++)
    {
        int end = i;           // 有序区间末尾
        int temp = a[end + 1]; // 待插入元素

        // 向前比较, 比tmp大则后移
        while (end >= 0 && a[end] > temp)
        {
            a[end + 1] = a[end];
            --end;
        }
        a[end + 1] = temp; // 插入元素
    }
}

void BubbleSort(int *a, int n)
{
    for (int j = 1; j < n; j++)
    {
        int flag = 0; // 标记是否有序

        // 一趟冒泡，确定一个最大元素
        for (int i = 0; i < n - j; i++)
        {
            if (a[i] > a[i + 1])
            {
                Swap(a[i], a[i + 1]);
                flag = 1;
            }
        }

        if (flag == 0) // 已有序，提前结束
            break;
    }
}

int main()
{
    int arr[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
     QuickSort(arr, 0, 8);
    //  MergeSort(arr, 9);
    // InsertSort(arr, 9);
    // BubbleSort(arr, 9);
    PrintArray(arr, 9);

    return 0;
}