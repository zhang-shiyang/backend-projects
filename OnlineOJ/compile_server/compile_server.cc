#include "compile_run.hpp"
#include "../comm/httplib.h"

using namespace ns_compile_and_run;
using namespace httplib;

// 帮助提示: 参数错误时打印用法
void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

// HTTP服务主入口: 提供在线编译运行接口
int main(int argc, char *argv[])
{
    // 校验启动参数
    if (argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    Server svr;

    svr.Get("/hello", [](const Request &req, Response &resp)
            { resp.set_content("hello httplib,你好 httplib!", "text/plain;charset=utf-8"); });

    // 注册服务接口: 接收JSON, 处理后返回JSON
    svr.Post("/compile_and_run", [](const Request &req, Response &resp)
        {
        std::string in_json = req.body; 
        std::string out_json; // 出参

        if(!in_json.empty())
        {
            // 调用核心编译运行服务
            CompileAndRun::Start(in_json,&out_json);
            resp.set_content(out_json,"application/json;charset=utf-8");
        } });

    // 启动服务器, 监听全部网卡
    svr.listen("0.0.0.0", atoi(argv[1]));
    return 0;
}