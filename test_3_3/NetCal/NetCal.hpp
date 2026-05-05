#pragma once

#include "Protocol.hpp"

// 计算器业务类
// 状态码: 0成功 1除零 2模零 3非法运算符
class Cal
{
public:
    // 处理请求, 返回响应
    Response Execute(Request &req)
    {
        // 默认结果和状态码都为0
        Response resp(0, 0);
        switch (req.Oper())
        {
        case '+':
            resp.SetResult(req.X() + req.Y());
            break;
        case '-':
            resp.SetResult(req.X() - req.Y());
            break;
        case '*':
            resp.SetResult(req.X() * req.Y());
            break;
        case '/':
        {
            if (req.Y() == 0)
            {
                resp.SetCode(1); 
            }
            else
            {
                resp.SetResult(req.X() / req.Y());
            }
        }
        break;
        case '%':
        {
            if (req.Y() == 0)
            {
                resp.SetCode(2); 
            }
            else
            {
                resp.SetResult(req.X() % req.Y());
            }
        }
        break;
        default:
            resp.SetCode(3); 
            break;
        }
        return resp;
    }
};