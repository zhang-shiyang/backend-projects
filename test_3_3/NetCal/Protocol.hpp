#pragma once

#include <iostream>
#include <string>
#include <memory>
#include <functional>
#include <jsoncpp/json/json.h>
#include "Socket.hpp"

using namespace SocketModule;

//  50\r\n{"x": 10, "y" : 20, "oper" : '+'}\r\n
//  50    {"x": 10, "y" : 20, "oper" : '+'}

// 请求类(客户端 -> 服务端)
class Request
{
public:
    Request() {}

    Request(int x, int y, char oper)
        : _x(x), _y(y), _oper(oper)
    {
    }

    // 序列化: 对象 -> JSON字符串
    std::string Serialize()
    {
        Json::Value root;
        root["x"] = _x;
        root["y"] = _y;
        root["oper"] = _oper;

        Json::FastWriter writer;
        return writer.write(root);
    }

    // 反序列化: JSON字符串 -> 对象
    bool Deserialize(std::string &in)
    {
        Json::Value root;
        Json::Reader reader;
        bool ok = reader.parse(in, root);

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


// 响应类(服务端 -> 客户端)
class Response
{
public:
    Response() {}

    Response(int result, int code)
        : _result(result), _code(code)
    {
    }

    // 序列化: 对象 -> JSON字符串
    std::string Serialize()
    {
        Json::Value root;
        root["result"] = _result;
        root["code"] = _code;

        Json::FastWriter writer;
        return writer.write(root);
    }

    // 反序列化: JSON字符串 -> 对象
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

    void SetResult(int res) { _result = res; }
    int GetResult() { return _result; }
    void SetCode(int code) { _code = code; }
    int GetCode() { return _code; }

    void ShowResult()
    {
        std::cout << "计算结果是: " << _result << "[" << _code << "]" << std::endl;
    }

    ~Response() {}

private:
    int _result;
    int _code; // 状态码
};


const std::string sep = "\r\n";

// 业务处理函数类型
using func_t = std::function<Response(Request &req)>;

// 协议处理类: 解决TCP粘包 + 序列化/反序列化
class Protocol
{
public:
    Protocol() {}

    Protocol(func_t func)
        : _func(func)
    {
    }

    // 编码: 添加长度报头, 解决粘包
    // 格式: 长度\r\nJSON串\r\n
    std::string Encode(const std::string &jsonstr)
    {
        std::string len = std::to_string(jsonstr.size()); 
        return len + sep + jsonstr + sep;                
    }

    // 解码: 从缓冲区提取完整报文   出参package
    bool Decode(std::string &buffer, std::string *package)
    {
        // 1. 提取长度
        ssize_t pos = buffer.find(sep);
        if (pos == std::string::npos) 
            return false;
        
        std::string len_str = buffer.substr(0, pos); // 截取pos个字符
        int len = std::stoi(len_str);

        // 2. 判断是否收到完整报文
        int total_len = len_str.size() + len + 2 * sep.size();
        if (buffer.size() < total_len) 
            return false;

        // 3. 提取有效报文
        *package = buffer.substr(pos + sep.size(), len);  
        buffer.erase(0, total_len);

        return true;
    }

    // 服务端: 接收并处理客户端请求
    void GetRequest(std::shared_ptr<Socket> &sock, InetAddr &client)
    {
        std::string buffer;
        while (true)
        {
            // 1. 读取客户端数据
            int n = sock->Recv(&buffer); 
            if (n > 0)
            {   
                // 2. 循环解析完整报文
                std::string package;
                while (Decode(buffer, &package))
                {
                    // 3. 反序列化请求
                    LOG(LogLevel::DEBUG) << client.StringAddr() << " 请求: " << package;
                    Request req;
                    if(!req.Deserialize(package))
                        continue;

                    // 4. 执行业务逻辑
                    Response resp = _func(req); 

                    // 5. 响应序列化 + 编码发送
                    std::string json = resp.Serialize(); 
                    std::string send_msg = Encode(json); 
                    sock->Send(send_msg);                 
                }
            }
            else if (n == 0) // 客户端关闭连接
            {
                LOG(LogLevel::INFO) << "client: " << client.StringAddr() << " 退出";
                break;
            }
            else // 读取错误
            {
                LOG(LogLevel::WARNING) << "client: " << client.StringAddr() << " 读取异常";
                break;
            }
        }
    }

    // 客户端: 接收服务器响应
    bool GetResponse(std::shared_ptr<Socket> &client, std::string &resp_buff, Response *resp)
    {
        while (true)
        {
            // 1. 读取服务端响应
            int n = client->Recv(&resp_buff);
            if (n > 0)
            {   
                // 2. 循环解析完整报文
                std::string package;
                while (Decode(resp_buff, &package))
                {
                    // 3. 反序列化响应
                    resp->Deserialize(package);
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
                return false;
            }
        }
    }

    // 客户端: 构建请求报文
    std::string BuildRequestString(int x, int y, char oper)
    {
        Request req(x, y, oper);
        std::string json = req.Serialize();
        return Encode(json);
    }

    ~Protocol() {}

private:
    func_t _func;
};