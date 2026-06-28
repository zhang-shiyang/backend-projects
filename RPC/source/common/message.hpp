#pragma once
#include "detail.hpp"
#include "fields.hpp"
#include "abstract.hpp"

//   BaseMessage（abstract.hpp）
//       └── JsonMessage          ← 统一 JSON 序列化/反序列化，持有 _body
//               ├── JsonRequest  ← 请求消息标记类（无额外字段）
//               │       ├── RpcRequest
//               │       ├── TopicRequest
//               │       └── ServiceRequest
//               └── JsonResponse ← 响应公共父类（含 rcode 字段与校验）
//                       ├── RpcResponse
//                       ├── TopicResponse
//                       └── ServiceResponse
namespace rpc
{

    // 服务提供者网络地址封装：IP字符串 + 端口号
    typedef std::pair<std::string, int> Address;

    // JSON消息基类，实现BaseMessage序列化/反序列化通用逻辑
    // 所有基于JSON承载业务体的消息都继承此类，内部持有Json::Value作为消息体
    class JsonMessage : public BaseMessage
    {
    public:
        using ptr = std::shared_ptr<JsonMessage>;

        // 将内部Json::Value消息体序列化为字符串报文
        virtual std::string serialize() override
        {
            std::string body;
            bool ret = JSON ::serialize(_body, body);
            if (ret == false)
            {
                return std::string();
            }
            return body;
        }

        // 将收到的字符串报文反序列化填充到内部Json::Value
        virtual bool unserialize(const std::string &msg) override
        {
            return JSON::unserialize(msg, _body);
        }

    protected:
        Json::Value _body; // JSON格式消息主体，存储所有业务字段
    };

    // 请求消息标记父类，仅做类型区分，无新增成员与逻辑
    // 所有请求类消息统一继承该类，方便类型判断
    class JsonRequest : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonRequest>;
    };

    // 响应消息公共父类，内置响应状态码rcode，自带基础校验逻辑
    // 所有响应类消息统一继承该类
    class JsonResponse : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonResponse>;

        // 校验响应基础字段合法性：必须存在合法rcode
        virtual bool check() override
        {
            if (_body[KEY_RCODE].isNull() == true)
            {
                ELOG("响应中没有响应状态码！");
                return false;
            }
            if (_body[KEY_RCODE].isIntegral() == false)
            {
                ELOG("响应状态码类型错误！");
                return false;
            }
            return true;
        }

        // 获取响应状态码
        virtual RCode rcode()
        {
            return (RCode)_body[KEY_RCODE].asInt();
        }

        // 设置响应状态码
        virtual void setRCode(RCode rcode)
        {
            _body[KEY_RCODE] = (int)rcode;
        }
    };

    // RPC调用请求消息
    // * JSON示例：{ "method": "Add", "parameters": { "num1": 1, "num2": 2 } }
    class RpcRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<RpcRequest>;

        // 校验RPC请求必填字段完整性与类型合法性
        virtual bool check() override
        {
            if (_body[KEY_METHOD].isNull() == true || _body[KEY_METHOD].isString() == false)
            {
                ELOG("RPC请求中没有方法名称或方法名称类型错误!");
                return false;
            }
            if (_body[KEY_PARAMS].isNull() == true || _body[KEY_PARAMS].isObject() == false)
            {
                ELOG("RPC请求中没有参数信息或参数信息类型错误!");
                return false;
            }
            return true;
        }

        // 获取调用方法名
        std::string method()
        {
            return _body[KEY_METHOD].asString();
        }

        // 设置调用方法名
        void setMethod(const std::string &method_name)
        {
            _body[KEY_METHOD] = method_name;
        }

        // 获取调用参数JSON对象
        Json::Value params()
        {
            return _body[KEY_PARAMS];
        }

        // 设置调用参数JSON对象
        void setParams(const Json::Value &params)
        {
            _body[KEY_PARAMS] = params;
        }
    };

    // 主题业务请求消息（创建/删除/订阅/取消订阅/发布消息）
    //  JSON示例：
    //  *   订阅：{ "topic_key": "news", "optype": TOPIC_SUBSCRIBE }
    //  *   发布：{ "topic_key": "news", "optype": TOPIC_PUBLISH, "topic_msg": "hello" }
    class TopicRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<TopicRequest>;

        // 校验主题请求字段合法性，发布消息额外校验消息体字段
        virtual bool check() override
        {
            if (_body[KEY_TOPIC_KEY].isNull() == true || _body[KEY_TOPIC_KEY].isString() == false)
            {
                ELOG("主题请求中没有主题名称或主题名称类型错误!");
                return false;
            }
            if (_body[KEY_OPTYPE].isNull() == true || _body[KEY_OPTYPE].isIntegral() == false)
            {
                ELOG("主题请求中没有操作类型或操作类型的类型错误！");
                return false;
            }
            // 发布消息必须携带topic_msg字段
            if (_body[KEY_OPTYPE].asInt() == (int)TopicOptype::TOPIC_PUBLISH &&
                (_body[KEY_TOPIC_MSG].isNull() == true || _body[KEY_TOPIC_MSG].isString() == false))
            {
                ELOG("主题消息发布请求中没有消息内容字段或消息内容类型错误！");
                return false;
            }
            return true;
        }

        // 获取主题名称
        std::string topicKey()
        {
            return _body[KEY_TOPIC_KEY].asString();
        }
        // 设置主题名称
        void setTopicKey(const std::string &key)
        {
            _body[KEY_TOPIC_KEY] = key;
        }
        // 获取主题操作类型
        TopicOptype optype()
        {
            return (TopicOptype)_body[KEY_OPTYPE].asInt();
        }
        // 设置主题操作类型
        void setOptype(TopicOptype optype)
        {
            _body[KEY_OPTYPE] = (int)optype;
        }
        // 获取发布的消息内容
        std::string topicMsg()
        {
            return _body[KEY_TOPIC_MSG].asString();
        }
        // 设置发布的消息内容
        void setTopicMsg(const std::string &msg)
        {
            _body[KEY_TOPIC_MSG] = msg;
        }
    };

    //  服务注册/发现/上下线请求消息
    // JSON Body 示例：
    //   注册：{ "method": "Add", "optype": 0,
    //           "host": { "ip": "127.0.0.1", "port": 9000 } }
    //   发现：{ "method": "Add", "optype": 1 }
    //   上下线通知：{ "method": "Add", "optype": 2/3, "host": { ... } }
    class ServiceRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<ServiceRequest>;

        // 校验服务请求字段：方法名、操作类型、主机地址按需校验
        virtual bool check() override
        {
            if (_body[KEY_METHOD].isNull() == true || _body[KEY_METHOD].isString() == false)
            {
                ELOG("服务请求中没有方法名称或方法名称类型错误！");
                return false;
            }
            if (_body[KEY_OPTYPE].isNull() == true || _body[KEY_OPTYPE].isIntegral() == false)
            {
                ELOG("服务请求中没有操作类型或操作类型的类型错误!");
                return false;
            }
            // 除服务发现外，注册/上下线操作必须携带完整host(ip+port)
            if (_body[KEY_OPTYPE].asInt() != (int)(ServiceOptype::SERVICE_DISCOVER) &&
                (_body[KEY_HOST].isNull() == true || _body[KEY_HOST].isObject() == false ||
                 _body[KEY_HOST][KEY_HOST_IP].isNull() == true || _body[KEY_HOST][KEY_HOST_IP].isString() == false ||
                 _body[KEY_HOST][KEY_HOST_PORT].isNull() == true || _body[KEY_HOST][KEY_HOST_PORT].isIntegral() == false))
            {
                ELOG("服务请求中主机地址信息错误！");
                return false;
            }
            return true;
        }

        // 获取服务名
        std::string method()
        {
            return _body[KEY_METHOD].asString();
        }
        // 设置服务名
        void setMethod(const std::string &name)
        {
            _body[KEY_METHOD] = name;
        }
        // 获取服务操作类型
        ServiceOptype optype()
        {
            return (ServiceOptype)_body[KEY_OPTYPE].asInt();
        }
        // 设置服务操作类型
        void setOptype(ServiceOptype optype)
        {
            _body[KEY_OPTYPE] = (int)optype;
        }

        // 解析JSON内host对象，封装为Address地址结构体返回
        Address host()
        {
            Address addr;
            addr.first = _body[KEY_HOST][KEY_HOST_IP].asString();
            addr.second = _body[KEY_HOST][KEY_HOST_PORT].asInt();
            return addr;
        }
        // 将Address地址写入JSON host字段
        void setHost(const Address &host)
        {
            Json::Value val;
            val[KEY_HOST_IP] = host.first;
            val[KEY_HOST_PORT] = host.second;
            _body[KEY_HOST] = val; // 单个 Provider 地址，写入 JSON 对象
        }
    };

    // RPC调用响应消息，携带调用结果result与状态码rcode
    // JSON Body 示例：
    // 成功：{ "rcode": 0, "result": 3 }
    // 失败：{ "rcode": 6, "result": null }
    class RpcResponse : public JsonResponse
    {
    public:
        using ptr = std ::shared_ptr<RpcResponse>;

        // 校验响应必须包含rcode与result结果字段
        virtual bool check() override
        {
            if (_body[KEY_RCODE].isNull() == true || _body[KEY_RCODE].isIntegral() == false)
            {
                ELOG("响应中没有响应状态码或状态码类型错误！");
                return false;
            }
            if (_body[KEY_RESULT].isNull() == true)
            {
                ELOG("响应中没有Rpc调用结果或结果类型错误! ");
                return false;
            }
            return true;
        }
        // 获取RPC返回结果
        Json::Value result()
        {
            return _body[KEY_RESULT];
        }
        // 设置RPC返回结果
        void setResult(const Json::Value &result)
        {
            _body[KEY_RESULT] = result;
        }
    };

    // 主题操作响应消息，仅继承基础响应能力，无额外字段
    // JSON Body 示例：{ "rcode": 0 }
    class TopicResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<TopicResponse>;
    };

    // 服务注册发现响应消息，服务发现场景携带服务地址数组列表
    //   JSON Body 示例：
    //   注册响应：{ "rcode": 0, "optype": 0 }
    //   发现响应：{ "rcode": 0, "optype": 1, "method": "Add",
    //               "host": [ { "ip": "127.0.0.1", "port": 9000 },
    //                         { "ip": "127.0.0.1", "port": 9001 } ] }
    class ServiceResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<ServiceResponse>;

        // 校验响应字段，服务发现响应额外校验method与host数组
        virtual bool check() override
        {
            if (_body[KEY_RCODE].isNull() == true || _body[KEY_RCODE].isIntegral() == false)
            {
                ELOG("响应中没有响应状态码或状态码类型错误！");
                return false;
            }
            if (_body[KEY_OPTYPE].isNull() == true || _body[KEY_OPTYPE].isIntegral() == false)
            {
                ELOG("响应中没有操作类型或操作类型的类型错误！");
                return false;
            }
            // 服务发现响应必须存在服务名与地址数组
            if (_body[KEY_OPTYPE].asInt() == (int)(ServiceOptype::SERVICE_DISCOVER) &&
                (_body[KEY_METHOD].isNull() == true || _body[KEY_METHOD].isString() == false ||
                 _body[KEY_HOST].isNull() == true || _body[KEY_HOST].isArray() == false))
            {
                ELOG("服务发现响应中响应信息字段错误！");
                return false;
            }
            return true;
        }

        // 获取本次操作类型
        ServiceOptype optype()
        {
            return (ServiceOptype)_body[KEY_OPTYPE].asInt();
        }
        // 设置本次操作类型
        void setOptype(ServiceOptype optype)
        {
            _body[KEY_OPTYPE] = (int)optype;
        }
        // 获取服务名称
        std::string method()
        {
            return _body[KEY_METHOD].asString();
        }
        // 设置服务名称
        void setMethod(const std::string &method)
        {
            _body[KEY_METHOD] = method;
        }

        // 批量写入多个服务节点地址到JSON数组
        void setHost(std::vector<Address> addrs)
        {
            for (auto &addr : addrs)
            {
                Json::Value val;
                val[KEY_HOST_IP] = addr.first;
                val[KEY_HOST_PORT] = addr.second;
                _body[KEY_HOST].append(val);
            }
        }

        // 读取JSON地址数组，转为Address数组返回
        std::vector<Address> hosts()
        {
            std::vector<Address> addrs;
            int sz = _body[KEY_HOST].size();
            for (int i = 0; i < sz; i++)
            {
                Address addr;
                addr.first = _body[KEY_HOST][i][KEY_HOST_IP].asString();
                addr.second = _body[KEY_HOST][i][KEY_HOST_PORT].asInt();
                addrs.push_back(addr);
            }
            return addrs;
        }
    };

    // 消息工厂类，统一创建各类消息对象
    // 两种创建方式：按MType类型创建、模板指定类型直接创建
    class MessageFactory
    {
    public:
        // 根据消息类型枚举创建对应空消息对象（用于反序列化解析报文）
        static BaseMessage::ptr create(MType mtype)
        {
            switch (mtype)
            {
            case MType::REQ_RPC:
                return std::make_shared<RpcRequest>();
            case MType::RSP_RPC:
                return std::make_shared<RpcResponse>();
            case MType::REQ_TOPIC:
                return std::make_shared<TopicRequest>();
            case MType::RSP_TOPIC:
                return std::make_shared<TopicResponse>();
            case MType::REQ_SERVICE:
                return std::make_shared<ServiceRequest>();
            case MType::RSP_SERVICE:
                return std::make_shared<ServiceResponse>();
            default:
                ELOG("未知消息类型:%d", (int)mtype);
                return nullptr;
            }
            return BaseMessage::ptr();
        }

        // 泛型模板创建指定消息子类，支持构造参数完美转发
        // T 具体消息类型  args 构造函数参数
        template <typename T, typename... Args>
        static std::shared_ptr<T> create(Args &&...args)
        {
            return std::make_shared<T>(std::forward<Args>(args)...);
        }
    };
}