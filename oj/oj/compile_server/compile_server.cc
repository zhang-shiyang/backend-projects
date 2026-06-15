// ============================================================================
// compile_server 主程序
// 职责: 接收 oj_server 转发的编译运行请求, 返回判题 JSON
// 用法: ./compile_server <port>  (如 8081/8082/8083)
// ============================================================================

#include "compile_run.hpp"
#include "../comm/httplib.h"

using namespace ns_compile_and_run;
using namespace httplib;

void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

int main(int argc, char *argv[])
{
    // 校验端口参数
    if (argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    Server svr;

    // POST /compile_and_run  -> 编译+运行+返回 verdict
    svr.Post("/compile_and_run", [](const Request &req, Response &resp)
    {
        std::string in_json = req.body;
        std::string out_json;

        if (!in_json.empty())
        {
            CompileAndRun::Start(in_json, &out_json);
            resp.set_content(out_json, "application/json;charset=utf-8");
        }
    });

    svr.listen("0.0.0.0", atoi(argv[1]));
    return 0;
}
