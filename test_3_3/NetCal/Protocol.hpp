#pragma once
#include <iostream>
#include <string>
#include <memory>
#include <functional>
#include <jsoncpp/json/json.h>
#include "Socket.hpp"

// 实现一个自定义的网络版本的计算器

using namespace SocketModule;

// 50\r\n{"x": 10, "y" : 20, "oper" : '+'}\r\n
//  50
//  {"x": 10, "y" : 20, "oper" : '+'}

// 请求类(客户端发给服务端)
class Request
{
public:
    Request() {}
    Request(int x, int y, char oper) : _x(x), _y(y), _oper(oper) {}

    // 序列化: 将参数转换为JSON字符串
    std::string Serialize()
    {
        Json::Value root;
        root["x"] = _x;
        root["y"] = _y;
        root["oper"] = _oper;
        Json::FastWriter writer;
        std::string s = writer.write(root);
        return s;
    }

    // 反序列化: 将接收的JSON字符串解析为参数
    bool Deserialize(std::string &in)
    {
        Json::Value root;
        Json::Reader reader;
        bool ok = reader.parse(in, root); // 解析JSON
        if (ok)
        {
            _x = root["x"].asInt();
            _y = root["y"].asInt();
            _oper = root["oper"].asInt();
        }
        return ok;
    }

    int X() { return _x; }
    int Y() { return _y; }
    char Oper() { return _oper; }

    ~Request() {}

private:
    int _x;
    int _y;
    char _oper;
};

// 响应类(服务端返回给客户端)
class Response
{
public:
    Response() {}
    Response(int result, int code) : _result(result), _code(code) {}

    // 序列化: 将结果和状态码转为JSON字符串
    std::string Serialize()
    {
        Json::Value root;
        root["result"] = _result;
        root["code"] = _code;
        Json::FastWriter writer;
        return writer.write(root);
    }

    // 反序列化: 将接收的字符串解析为结果和状态码
    bool Deserialize(std::string &in)
    {
        Json::Value root;
        Json::Reader reader;
        bool ok = reader.parse(in, root);
        if (ok)
        {
            _result = root["result"].asInt();
            _code = root["code"].asInt();
        }
        return ok;
    }

    void SetResult(int res) { _result = res; } // 设置计算结果
    int GetResult() { return _result; }        // 获取计算结果
    void SetCode(int code) { _code = code; }   // 设置状态码
    int GetCode() { return _code; }            // 获取状态码
    void ShowResult()
    {
        std::cout << "计算结果是: " << _result << "[" << _code << "]" << std::endl;
    }

    ~Response() {}

private:
    int _result; // 计算结果
    int _code;   // 状态码
};

const std::string sep = "\r\n"; // 分隔长度和数据

// 函数类型(接收Request, 返回Response)
using func_t = std::function<Response(Request &req)>;

// 协议处理类(解决TCP粘包+序列化/反序列化)
class Protocol
{
public:
    Protocol() {}
    Protocol(func_t func) : _func(func) {} // 传入具体的计算逻辑函数

    // 编码: 给JSON字符串加上长度和分隔符(解决粘包)   长度\r\nJSON串\r\n
    std::string Encode(const std::string &jsonstr)
    {
        std::string len = std::to_string(jsonstr.size()); // JSON串长度
        return len + sep + jsonstr + sep;                 // 完整报文
    }

    // 解码: 从接收缓冲区提取完整报文(解决粘包)
    bool Decode(std::string &buffer, std::string *package)
    {
        // 1. 查找第一个分隔符, 提取长度
        ssize_t pos = buffer.find(sep);
        if (pos == std::string::npos) // 无分隔符,数据不完整
            return false;
        std::string package_len_str = buffer.substr(0, pos); // 长度字符串
        int package_len_int = std::stoi(package_len_str);

        // 2. 检查缓冲区是否包含完整报文
        int target_len = package_len_str.size() + package_len_int + 2 * sep.size();
        if (buffer.size() < target_len) // 数据长度不足
            return false;

        // 3. 提取完整JSON报文, 并从缓冲区删除已处理的数据
        *package = buffer.substr(pos + sep.size(), package_len_int); // 提取JSON串
        buffer.erase(0, target_len);

        return true;
    }

    // 服务端专用: 读取客户端请求，处理并返回响应
    void GetRequest(std::shared_ptr<Socket> &sock, InetAddr &client)
    {
        std::string buffer_queue; // 接收缓冲区
        while (true)
        {
            int n = sock->Recv(&buffer_queue); // 从客户端读取数据
            if (n > 0)                         // n: 成功读取的字节数
            {
                std::string json_package;
                // 循环解码: 处理缓冲区中所有的完整报文
                while (Decode(buffer_queue, &json_package))
                {
                    LOG(LogLevel::DEBUG) << client.StringAddr() << " 请求: " << json_package;
                    Request req;
                    bool ok = req.Deserialize(json_package);
                    if (!ok) // 解析失败跳过
                        continue;

                    Response resp = _func(req); // 执行计算, 生成响应
                    std::string json_str = resp.Serialize(); // 序列化
                    std::string send_str = Encode(json_str); // 编码: 添加长度报头
                    sock->Send(send_str);                    // 直接发送
                }
            }
            else if (n == 0) // 客户端关闭连接
            {
                LOG(LogLevel::INFO) << "client:" << client.StringAddr() << " Quit!";
                break;
            }
            else // 读取错误
            {
                LOG(LogLevel::WARNING) << "client:" << client.StringAddr() << ", recv error";
                break;
            }
        }
    }

    // 客户端专用: 读取服务端响应, 解析为Response对象
    bool GetResponse(std::shared_ptr<Socket> &client, std::string &resp_buff, Response *resp)
    {
        while (true)
        {
            int n = client->Recv(&resp_buff); // 从服务端读取响应
            if (n > 0)                        // 读取成功
            {
                std::string json_package;
                while (Decode(resp_buff, &json_package)) // 解码完整报文
                {
                    resp->Deserialize(json_package); // 解析为响应对象
                }
                return true;
            }
            else if (n == 0) // 服务端关闭连接
            {
                std::cout << "server quit" << std::endl;
                return false;
            }
            else // 读取错误
            {
                std::cout << "recv error" << std::endl;
            }
        }
    }

    // 客户端专用: 构建编码后的请求字符串(直接用于发送)
    std::string BuildRequestString(int x, int y, char oper)
    {
        Request req(x, y, oper);
        std::string json_req = req.Serialize();
        return Encode(json_req); // 编码后返回完整报文
    }

    ~Protocol() {}

private:
    func_t _func; // 计算逻辑函数
};