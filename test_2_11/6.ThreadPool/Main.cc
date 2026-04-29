#include"Log.hpp"
#include"ThreadPool.hpp"
#include"Task.hpp"

#include<memory>

using namespace LogModule;
using namespace ThreadPoolModule;

int main()
{
    // 开启控制台日志
    Enable_Console_Log_Strategy();

    // 提交10个下载任务
    int count= 10;
    while(count)
    {
        sleep(1);
        ThreadPool<task_t>::GetInstance()->Enqueue(Download);
        count--;
    }

    // 停止并等待线程池
    ThreadPool<task_t>::GetInstance()->Stop();
    ThreadPool<task_t>::GetInstance()->Join();

    return 0;
}

