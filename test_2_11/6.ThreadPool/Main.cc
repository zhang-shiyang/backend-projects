#include"Log.hpp"
#include"ThreadPool.hpp"
#include"Task.hpp"

#include<memory>

using namespace LogModule;
using namespace ThreadPoolModule;

int main()
{
    // 启用控制台日志
    Enable_Console_Log_Strategy();

    int count= 10;
    // 循环添加10个下载任务
    while(count) 
    {
        sleep(1);
        // 获取单例线程池, 提交任务
        ThreadPool<task_t>::GetInstance()->Enqueue(Download); 
        count--;
    }

    // 停止线程池并等待线程退出
    ThreadPool<task_t>::GetInstance()->Stop();
    ThreadPool<task_t>::GetInstance()->Join();

    return 0;
}