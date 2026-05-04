#include <iostream>
#include <memory>
#include "Route.hpp"
#include "UdpServer.hpp"
#include "ThreadPool.hpp"

using namespace ThreadPoolModule;

// 任务类型
using task_t = std::function<void()>;

// ./udpserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: " << argv[0] << " port" << std::endl;
        return 1;
    }

    uint16_t port = std::stoi(argv[1]);
    Enable_Console_Log_Strategy();

    // 1. 创建路由对象
    Route r;

    //  2. 获取线程池单例
    auto tp = ThreadPool<task_t>::GetInstance();

    // 3. 创建UDP服务器: 收到消息 -> 提交线程池 -> 群聊转发
    std::unique_ptr<UdpServer> usvr = std::make_unique<UdpServer>(port, 
        [&r, &tp](int sockfd, const std::string &message, InetAddr &peer)
    { 
        // 绑定路由处理任务
        task_t t = std::bind(&Route::MessageRoute, &r, sockfd, message, peer);
        // 把任务扔进线程池
        tp->Enqueue(t); 
    });

    // 4. 初始化服务器
    usvr->Init();

    // 5. 启动服务器
    usvr->Start();

    return 0;
}
