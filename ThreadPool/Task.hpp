#pragma once

#include <iostream>
#include <unistd.h>
#include <functional>

// 任务类型: 无返回值、无参数
using task_t = std::function<void()>;

// 下载任务示例
void Download()
{
    std::cout << "我是一个下载任务..." << std::endl;
    sleep(3);
}

// 计算任务类(加分任务)
class Task
{
public:
    Task() = default;
    Task(int x, int y) : _x(x), _y(y) {}

    // 执行任务: 两数相加
    void Execute()
    {
        _result = _x + _y;
    }

    int X() { return _x; }
    int Y() { return _y; }
    int Result() { return _result; }

private:
    int _x;      // 操作数1
    int _y;      // 操作数2
    int _result; // 计算结果
};