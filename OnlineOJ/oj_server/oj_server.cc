#include <iostream>
#include <signal.h>

#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ControlModule;

// 全局控制层指针,用于信号回调
static Control *ctrl_ptr = nullptr;

// 信号处理函数: 恢复所有机器
void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{
    signal(SIGQUIT, Recovery); // "ctrl+\"

    // 创建HTTP服务器对象
    Server svr;

    // 实例化控制核心
    Control ctrl;
    ctrl_ptr = &ctrl;

    // 1. 路由: 获取所有题目列表页面
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &resp)
            { 
        std::string html; // 出参
        // 控制层获取所有题目并渲染网页
        ctrl.AllQuestions(&html);
        // 响应HTML页面给浏览器
        resp.set_content(html, "text/html; charset=utf-8"); });

    // 2. 路由: 根据题目编号获取单题详情页
    // /question/100 -> 正则匹配
    // R"()", 原始字符串raw string,保持字符串内容的原貌，不用做相关的转义
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp)
            {
        // 提取URL中的题目编号
        std::string number = req.matches[1];
        std::string html; // 出参
        // 控制层获取单题并渲染网页
        ctrl.Question(number,&html);
        resp.set_content(html,"text/html; charset=utf-8"); });

    // 3. 路由: 用户提交代码, 执行判题
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp)
             {
        std::string number=req.matches[1];
        std::string result_json; // 出参
        // 执行判题, 返回JSON结果
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8"); });

    // 设置静态资源根目录
    svr.set_base_dir("./wwwroot");
    // 启动服务器,监听8080端口
    svr.listen("0.0.0.0", 8080);

    return 0;
}