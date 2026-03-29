#pragma once

#include "Socket.hpp"
#include "Log.hpp"
#include "Util.hpp"
#include "TcpServer.hpp"
#include <unordered_map>
#include <vector>

using namespace SocketModule;
using namespace LogModule;

const std::string gspace = " ";         // 空格分隔符
const std::string glinespace = "\r\n"; // 行分隔符
const std::string glinesep = ": ";     // 键值分隔符

const std::string webroot = "./wwwroot";   // 网站根目录
const std::string homepage = "index.html"; // 默认首页
const std::string page_404 = "/404.html";  // 404页面

// HTTP请求类
class HttpRequest
{
public:
    HttpRequest() : _is_interact(false) {}

    // 请求序列化(未实现)
    std::string Serialize()
    {
        return std::string();
    }

    // 解析请求行
    void ParseReqLine(std::string &reqline)
    {
        // 格式: GET / HTTP/1.1
        std::stringstream ss(reqline);
        ss >> _method >> _uri >> _version; // 拆分方法、URI、版本
    }

    // 反序列化请求数据
    bool Deserialize(std::string &reqstr)
    {
        // 1. 提取请求行
        std::string reqline;
        bool res = Util::ReadOneLine(reqstr, &reqline, glinespace);
        LOG(LogLevel::DEBUG) << reqline;

        // 2. 解析请求行
        ParseReqLine(reqline);

        // 拼接文件路径
        if (_uri == "/")
            _uri = webroot + _uri + homepage; // 根目录跳转首页
        else
            _uri = webroot + _uri;

        LOG(LogLevel::DEBUG) << "_method: " << _method;
        LOG(LogLevel::DEBUG) << "_uri: " << _uri;
        LOG(LogLevel::DEBUG) << "_version: " << _version;

        // 提取GET参数
        const std::string temp = "?";
        auto pos = _uri.find(temp);
        if (pos == std::string::npos)
        {
            return true;
        }

        // 分离参数和URI
        _args = _uri.substr(pos + temp.size());
        _uri = _uri.substr(0, pos);
        _is_interact = true; // 标记为动态交互

        return true;
    }

    // 获取URI
    std::string Uri()
    {
        return _uri;
    }

    // 判断是否动态交互
    bool isInteract()
    {
        return _is_interact;
    }

    // 获取请求参数
    std::string Args()
    {
        return _args;
    }

    ~HttpRequest() {}

private:
    std::string _method;  // 请求方法
    std::string _uri;     // 请求资源路径
    std::string _version; // HTTP版本

    std::unordered_map<std::string, std::string> _headers; // 请求头
    std::string _blankline;                                // 空行
    std::string _text;                                     // 请求体
    std::string _args;                                     // 请求参数
    bool _is_interact;                                     // 交互标记
};

// HTTP响应类
class HttpResponse
{
public:
    HttpResponse()
        : _blankline(glinespace),
          _version("HTTP/1.0")
    {
    }

    // 响应序列化
    std::string Serialize()
    {
        // 拼接状态行
        std::string status_line = _version + gspace + std::to_string(_code) + gspace + _desc + glinespace;
        // 拼接响应头
        std::string resp_header;
        for (auto &header : _headers)
        {
            std::string line = header.first + glinesep + header.second + glinespace;
            resp_header += line;
        }

        return status_line + resp_header + _blankline + _text;
    }

    // 设置目标文件
    void SetTargetFile(const std::string &target)
    {
        _targetfile = target;
    }

    // 设置响应状态码
    void SetCode(int code)
    {
        _code = code;
        switch (_code)
        {
        case 200:
            _desc = "OK";
            break;
        case 404:
            _desc = "Not Found";
            break;
        case 301:
            _desc = "Moved Permanently";
            break;
        case 302:
            _desc = "See Other";
            break;
        default:
            break;
        }
    }

    // 设置响应头
    void SetHeader(const std::string &key, const std::string &value)
    {
        auto iter = _headers.find(key);
        if (iter != _headers.end())
            return;
        _headers.insert(std::make_pair(key, value));
    }

    // 文件后缀转Content-Type
    std::string Uri2Suffix(const std::string &targetfile)
    {
        // 查找文件后缀
        auto pos = targetfile.rfind(".");
        if (pos == std::string::npos)
        {
            return "text/html";
        }

        std::string suffix = targetfile.substr(pos);
        if (suffix == ".html" || suffix == ".html")
            return "text/html";
        else if (suffix == ".jpg")
            return "image/jpg";
        else
            return "";
    }

    // 构建HTTP响应
    bool MakeResponse()
    {
        // 忽略图标请求
        if (_targetfile == "./wwwroot/favicon.ico")
        {
            LOG(LogLevel::DEBUG) << "用户请求: " << _targetfile << "忽略它";
            return false;
        }

        // 重定向测试
        if (_targetfile == "./wwwroot/redir_test")
        {
            SetCode(302);
            SetHeader("Location", "http://www.qq.com/");
            return true;
        }
        // 读取文件内容
        int filesize = 0;
        bool res = Util::ReadFileContent(_targetfile, &_text);
        if (!res)
        {
            // 文件不存在, 返回404
            _text = "";
            LOG(LogLevel::WARNING) << "client want get : " << _targetfile << " but not found";
            SetCode(404);
            _targetfile = webroot + page_404;
            filesize = Util::FileSize(_targetfile);
            Util::ReadFileContent(_targetfile, &_text);

            // 设置响应头
            std::string suffix = Uri2Suffix(_targetfile);
            SetHeader("Content-Type", suffix);
            SetHeader("Content-Length", std::to_string(filesize));
        }
        else
        {
            // 文件存在, 返回200
            LOG(LogLevel::DEBUG) << "读取文件: " << _targetfile;
            SetCode(200);
            filesize = Util::FileSize(_targetfile);
            std::string suffix = Uri2Suffix(_targetfile);
            SetHeader("Content-Type", suffix);
            SetHeader("Content-Length", std::to_string(filesize));
            SetHeader("Set-Cookie", "username=zhangsan;");
            // SetHeader("Set-Cookie","passwd=123456;");
        }
        return true;
    }

    // 设置响应体
    void SetText(const std::string &t)
    {
        _text = t;
    }

    // 响应反序列化(未实现)
    bool Deserialize(std::string &reqstr)
    {
        return true;
    }

    ~HttpResponse() {}

public:
    std::string _version; // HTTP版本
    int _code;            // 响应码
    std::string _desc;    // 响应描述

    std::unordered_map<std::string, std::string> _headers; // 响应头
    std::vector<std::string> cookie;                       // Cookie
    std::string _blankline;                                // 空行
    std::string _text;                                     // 响应体
    std::string _targetfile;                               // 目标文件路径
};

// HTTP请求处理函数类型
using http_func_t = std::function<void(HttpRequest &req, HttpResponse &resp)>;

// HTTP服务器类(支持静态/动态服务)
class Http
{
public:
    Http(uint16_t port)
        : tsvrp(std::make_unique<TcpServer>(port))
    {
    }

    // 处理HTTP请求
    void HandlerHttpRequest(std::shared_ptr<Socket> &sock, InetAddr &client)
    {
        // 接收客户端请求
        std::string httpreqstr;
        int n = sock->Recv(&httpreqstr);
        if (n > 0)
        {
            std::cout << "############################" << std::endl;
            std::cout << httpreqstr;
            std::cout << "############################" << std::endl;

            HttpRequest req;
            HttpResponse resp;
            req.Deserialize(httpreqstr); // 反序列化请求

            // 动态交互请求
            if (req.isInteract())
            {
                // 路由匹配
                if (_route.find(req.Uri()) == _route.end())
                {
                    // 未找到路由
                }
                else
                {
                    // 执行绑定的服务函数
                    _route[req.Uri()](req, resp);
                    std::string response_str = resp.Serialize();
                    sock->Send(response_str);
                }
            }
            else
            {
                // 静态资源请求
                resp.SetTargetFile(req.Uri());
                if (resp.MakeResponse())
                {
                    std::string response_str = resp.Serialize();
                    sock->Send(response_str);
                }
            }
        }

// #ifdef DEBUG
//         // 调试模式: 直接返回首页
//         std::string httpreqstr;
//         sock->Recv(&httpreqstr);
//         std::cout << httpreqstr;
//         HttpResponse resp;
//         resp._version = "HTTP/1.1";
//         resp._code = 200;
//         resp._desc = "OK";

//         std::string filename = webroot + homepage; // ./wwwroot/index.html
//         bool res = Util::ReadFileContent(filename, &(resp._text));
//         std::string response_str = resp.Serialize();
//         sock->Send(response_str);
// #endif
    }

    // 启动HTTP服务器
    void Start()
    {
        // 绑定请求处理函数
        tsvrp->Start([this](std::shared_ptr<Socket> &sock, InetAddr &client)
                     { this->HandlerHttpRequest(sock, client); });
    }

    // 注册动态服务路由
    void RegisterService(const std::string name, http_func_t h)
    {
        std::string key = webroot + name; // ./wwwroot/login
        auto iter = _route.find(key);
        if (iter == _route.end())
        {
            _route.insert(std::make_pair(key, h));
        }
    }

    ~Http()
    {
    }

private:
    std::unique_ptr<TcpServer> tsvrp; // TCP服务器对象
    std::unordered_map<std::string, http_func_t> _route; // 服务路由表
};