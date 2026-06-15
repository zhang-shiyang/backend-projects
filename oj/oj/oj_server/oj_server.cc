// ============================================================================
// oj_server 主程序
// 职责: 提供 Web 页面(题目列表/详情)和判题 API, 转发到 compile_server
// 端口: 8080
// ============================================================================

#include <iostream>
#include <signal.h>
#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control *ctrl_ptr = nullptr;

// SIGQUIT(Ctrl+\) 回调: 恢复所有离线的 compile_server
void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{
    // 注册运维信号
    signal(SIGQUIT, Recovery);

    Server svr;
    Control ctrl;
    ctrl_ptr = &ctrl;

    // GET /all_questions  -> 题目列表页
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &resp)
    {
        std::string html;
        ctrl.AllQuestions(&html);
        resp.set_content(html, "text/html; charset=utf-8");
    });

    // GET /question/{题号}  -> 单题详情页(含代码编辑器)
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number = req.matches[1];
        std::string html;
        ctrl.Question(number, &html);
        resp.set_content(html, "text/html; charset=utf-8");
    });

    // POST /judge/{题号}  -> 提交代码判题, 返回 JSON verdict
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number = req.matches[1];
        std::string result_json;
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8");
    });

    // 静态资源: wwwroot/index.html 等
    svr.set_base_dir("./wwwroot");

    // 启动服务
    svr.listen("0.0.0.0", 8080);
    return 0;
}
