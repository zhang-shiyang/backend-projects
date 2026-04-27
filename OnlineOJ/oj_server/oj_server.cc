#include <iostream>
#include <signal.h>
#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control *ctrl_ptr = nullptr;

// 信号处理: 恢复所有离线机器
void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{
    // 注册信号: Ctrl+\ 触发机器上线
    signal(SIGQUIT, Recovery); 

    Server svr;
    Control ctrl;
    ctrl_ptr = &ctrl;

    // 获取所有题目列表
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &resp)
    {
        std::string html; // 出参
        ctrl.AllQuestions(&html);
        resp.set_content(html, "text/html; charset=utf-8"); 
    });

    // 获取单题详情
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number = req.matches[1];
        std::string html; 
        ctrl.Question(number,&html);
        resp.set_content(html,"text/html; charset=utf-8"); 
    });

    // 提交判题
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number=req.matches[1];
        std::string result_json; // 出参
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8"); 
    });

    // 静态资源路径
    svr.set_base_dir("./wwwroot");
    // 启动服务
    svr.listen("0.0.0.0", 8080);

    return 0;
}