#include"Http.hpp"

// 登录业务处理函数
void Login(HttpRequest& req,HttpResponse& resp)
{   
    // 打印请求参数日志
    LOG(LogLevel::DEBUG) << req.Args() << ", 我们成功进入到了处理数据的逻辑";
    std::string text = "hello: " + req.Args(); // 拼接响应内容

    // 构建登录响应
    resp.SetCode(200);
    resp.SetHeader("Content-Type", "text/plain");
    resp.SetHeader("Content-Length", std::to_string(text.size()));
    resp.SetText(text);
}

// http服务器主函数
// ./myhttp port
int main(int argc,char* argv[])
{
    if(argc!=2)
    {
        std::cout << "Usage: " << argv[0] << " port" << std::endl;
        exit(USAGE_ERR);
    }
    uint16_t port = std::stoi(argv[1]);

    // 创建HTTP服务器对象
    std::unique_ptr<Http> httpsvr = std::make_unique<Http>(port);
    // 注册登录服务路由
    httpsvr->RegisterService("/login", Login);
    // 启动服务器
    httpsvr->Start();

    return 0;
}
