#pragma once

#include <unordered_map>
#include <vector>
#include "Log.hpp"
#include "Socket.hpp"
#include "TcpServer.hpp"
#include "Util.hpp"

using namespace LogModule;
using namespace SocketModule;

// HTTP协议常量定义
const std::string gspace = " ";        // 空格分隔符
const std::string glinespace = "\r\n"; // 行分隔符
const std::string glinesep = ": ";     // 头键值分隔符

// 网站路径配置
const std::string webroot = "./wwwroot";   // 网站根目录
const std::string homepage = "index.html"; // 默认首页
const std::string page_404 = "/404.html";  // 404页面

// HTTP请求类: 解析客户端请求
class HttpRequest
{
public:
    HttpRequest() : _is_interact(false) {}

    // 解析请求行: 提取请求方法、URL、HTTP版本
    void ParseReqLine(std::string &reqline)
    {
        std::stringstream ss(reqline);
        ss >> _method >> _uri >> _version;
    }

    // 反序列化: 解析完整HTTP请求字符串
    bool Deserialize(std::string &reqstr)
    {
        // 1. 读取并解析请求行
        std::string reqline;
        Util::ReadOneLine(reqstr, &reqline, glinespace);
        LOG(LogLevel::DEBUG) << reqline;
        ParseReqLine(reqline);

        // 2. 拼接实际资源文件路径
        if (_uri == "/")
            _uri = webroot + _uri + homepage;
        else
            _uri = webroot + _uri;

        LOG(LogLevel::DEBUG) << "_method: " << _method;
        LOG(LogLevel::DEBUG) << "_uri: " << _uri;
        LOG(LogLevel::DEBUG) << "_version: " << _version;

        // 3. 解析GET请求参数
        const std::string temp = "?";
        auto pos = _uri.find(temp);
        if (pos == std::string::npos)
        {
            return true;
        }

        // 分离URL和参数, 标记为动态请求
        _args = _uri.substr(pos + temp.size());
        _uri = _uri.substr(0, pos);
        _is_interact = true;

        return true;
    }

    // 获取请求资源路径
    std::string Uri() { return _uri; }
    // 判断是否为动态交互请求
    bool isInteract() { return _is_interact; }
    // 获取请求参数
    std::string Args() { return _args; }

    ~HttpRequest() {}

private:
    std::string _method;  // 请求方法(GET/POST)
    std::string _uri;     // 请求资源路径
    std::string _version; // HTTP版本

    std::unordered_map<std::string, std::string> _headers; // 请求头
    std::string _blankline;                                // 空行
    std::string _text;                                     // 请求体
    std::string _args;                                     // 请求参数
    bool _is_interact;                                     // 是否动态交互请求
};

// HTTP响应类: 构建服务端响应
class HttpResponse
{
public:
    HttpResponse()
        : _blankline(glinespace),
          _version("HTTP/1.0")
    {
    }

    // 序列化: 将响应拼接为HTTP协议字符串
    std::string Serialize()
    {
        // 1. 拼接状态行
        std::string status_line = _version + gspace + std::to_string(_code) + gspace + _desc + glinespace;
        // 2. 拼接响应头
        std::string resp_header;
        for (auto &header : _headers)
        {
            resp_header += header.first + glinesep + header.second + glinespace;
        }

        // 3. 组合完整响应报文
        return status_line + resp_header + _blankline + _text;
    }

    // 设置要访问的目标文件
    void SetTargetFile(const std::string &target)
    {
        _targetfile = target;
    }

    // 设置响应状态码及描述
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

    // 添加响应头
    void SetHeader(const std::string &key, const std::string &value)
    {
        if (_headers.find(key) == _headers.end())
            _headers.insert({key, value});
    }

    // 根据文件后缀获取Content-Type
    std::string Uri2Suffix(const std::string &targetfile)
    {
        auto pos = targetfile.rfind(".");
        if (pos == std::string::npos)
            return "text/html";

        std::string suffix = targetfile.substr(pos);
        if (suffix == ".html")
            return "text/html";
        else if (suffix == ".jpg")
            return "image/jpg";
        else
            return "";
    }

    // 构建响应: 读取文件、设置状态码、响应头
    bool MakeResponse()
    {
        // 1. 忽略浏览器图标请求
        if (_targetfile == "./wwwroot/favicon.ico")
        {
            LOG(LogLevel::DEBUG) << "用户请求: " << _targetfile << "忽略它";
            return false;
        }

        // 2. 测试重定向
        if (_targetfile == "./wwwroot/redir_test")
        {
            SetCode(302);
            SetHeader("Location", "http://www.qq.com/");
            return true;
        }

        // 3. 读取目标文件内容
        int filesize = 0;
        bool res = Util::ReadFileContent(_targetfile, &_text);
        if (!res)
        {
            // 文件不存在, 返回404页面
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
        }

        // 4. 统一设置响应头
        std::string suffix = Uri2Suffix(_targetfile);
        SetHeader("Content-Type", suffix);
        SetHeader("Content-Length", std::to_string(filesize));
        SetHeader("Set-Cookie", "username=zhangsan;");

        return true;
    }

    // 设置响应体内容
    void SetText(const std::string &t) { _text = t; }
    // 响应反序列化(预留)
    bool Deserialize(std::string &reqstr) { return true; }

    ~HttpResponse() {}

public:
    std::string _version;                                  // HTTP版本
    int _code;                                             // 响应状态码
    std::string _desc;                                     // 状态描述
    std::unordered_map<std::string, std::string> _headers; // 响应头
    std::vector<std::string> cookie;                       // Cookie信息
    std::string _blankline;                                // 空行
    std::string _text;                                     // 响应体
    std::string _targetfile;                               // 目标文件路径
};

// 动态请求处理函数类型
using http_func_t = std::function<void(HttpRequest &req, HttpResponse &resp)>;

// HTTP服务器类: 支持静态资源+动态服务
class Http
{
public:
    Http(uint16_t port)
        : tsvrp(std::make_unique<TcpServer>(port))
    {
    }

    // 处理单个HTTP请求
    void HandlerHttpRequest(std::shared_ptr<Socket> &sock, InetAddr &client)
    {
        // 1. 接收客户端请求数据
        std::string httpreqstr;
        int n = sock->Recv(&httpreqstr);
        if (n < 0)
            return;

        std::cout << "############################" << std::endl;
        std::cout << httpreqstr;
        std::cout << "############################" << std::endl;

        // 2. 解析请求
        HttpRequest req;
        HttpResponse resp;
        req.Deserialize(httpreqstr);

        // 3. 动态请求: 执行注册的服务函数
        if (req.isInteract())
        {
            if (_route.count(req.Uri()))
            {
                _route[req.Uri()](req, resp);
                sock->Send(resp.Serialize());
            }
        }
        // 4. 静态请求: 返回对应文件
        else
        {
            resp.SetTargetFile(req.Uri());
            if (resp.MakeResponse())
            {
                sock->Send(resp.Serialize());
            }
        }
    }

    // 启动HTTP服务器
    void Start()
    {
        // 绑定请求处理函数
        tsvrp->Start([this](std::shared_ptr<Socket> &sock, InetAddr &client)
        { 
            this->HandlerHttpRequest(sock, client);          
        });
    }

    // 注册动态服务路由
    void RegisterService(const std::string name, http_func_t h)
    {
        std::string key = webroot + name;
        if (_route.find(key) == _route.end())
        {
            _route.insert({key, h});
        }
    }

    ~Http()
    {
    }

private:
    std::unique_ptr<TcpServer> tsvrp;                    // TCP服务器实例
    std::unordered_map<std::string, http_func_t> _route; // 动态路由表
};