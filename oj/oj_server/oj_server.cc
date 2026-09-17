#include <iostream>
#include <signal.h>
#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control *ctrl_ptr = nullptr;

// 信号处理函数: 恢复所有离线机器
void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{
    // 注册信号：按下 Ctrl+\ 触发机器重置上线
    signal(SIGQUIT, Recovery); 

    Server svr;
    Control ctrl;
    ctrl_ptr = &ctrl;

    // 路由1：获取所有题目列表页面
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &resp)
    {
        std::string html;
        ctrl.AllQuestions(&html);
        resp.set_content(html, "text/html; charset=utf-8"); 
    });

    // 路由2：获取指定题号的题目详情页
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number = req.matches[1];
        std::string html; 
        ctrl.Question(number,&html);
        resp.set_content(html,"text/html; charset=utf-8"); 
    });

    // 路由3：提交代码，进行判题
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp)
    {
        std::string number=req.matches[1];
        std::string result_json; // 出参
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8"); 
    });

    // 设置静态资源目录
    svr.set_base_dir("./wwwroot");
    // 启动服务器，监听 8080 端口
    svr.listen("0.0.0.0", 8080);

    return 0;
}