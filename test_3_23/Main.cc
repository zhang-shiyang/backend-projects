#include"Http.hpp"

// 登录业务处理
void Login(HttpRequest& req,HttpResponse& resp)
{   
    // 打印请求参数
    LOG(LogLevel::DEBUG) << req.Args() << " 进入登录处理逻辑";
    std::string text = "hello: " + req.Args();

    // 构建响应
    resp.SetCode(200);
    resp.SetHeader("Content-Type", "text/plain");
    resp.SetHeader("Content-Length", std::to_string(text.size()));
    resp.SetText(text);
}

// ./myhttp port
int main(int argc,char* argv[])
{
    if(argc!=2)
    {
        std::cout << "Usage: " << argv[0] << " port" << std::endl;
        exit(USAGE_ERR);
    }

    uint16_t port = std::stoi(argv[1]);

    // 创建服务器
    std::unique_ptr<Http> httpsvr = std::make_unique<Http>(port);
    // 注册动态接口
    httpsvr->RegisterService("/login", Login);
    // 启动服务器
    httpsvr->Start();

    return 0;
}
