#include"compile_run.hpp"
#include"../comm/httplib.h"

using namespace compile_and_runModule;
using namespace httplib;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

// HTTP服务器, 提供在线编译运行服务
int main(int argc,char* argv[])
{
    // 1. 检查参数: 必须带端口号
    if(argc!=2)
    {
        Usage(argv[0]);
        return 1;
    }

    // 2. 创建HTTP服务器对象
    Server svr;

    // 3. 注册接口: POST /compile_and_run
    // 用户提交JSON -> 调用CompileAndRun::Start -> 返回JSON结果
    svr.Post("./compile_and_run",[](const Request& req, Response& resp){
        std::string in_json = req.body; // // 拿到用户提交的JSON（代码+输入+限制）
        std::string out_json; // 出参
        if(!in_json.empty())
        {
            // 编译+运行
            CompileAndRun::Start(in_json,&out_json);
            // 返回JSON给用户
            resp.set_content(out_json,"application/json;charset=utf-8");
        }
    });

    // 4. 启动服务器, 监听0.0.0.0:端口
    svr.listen("0.0.0.0",atoi(argv[1]));
    return 0;
}