// message.hpp —— 消息类层（BaseMessage 的具体实现）
//
// 【在框架中的位置】
//
//   fields.hpp   → 枚举与 JSON 字段名（KEY_*）
//   detail.hpp   → JSON 工具、日志、UUID
//   abstract.hpp → BaseMessage 抽象接口（rid / mtype / 纯虚函数）
//   message.hpp  → 本文件：6 种具体消息类 + MessageFactory
//   net.hpp      → LVProtocol 负责二进制打包，内部调用本文件的 serialize/unserialize
//   dispatcher.hpp → 按 mtype 将 BaseMessage 分发给业务 Handler
//
// 【三大业务域与测试用例】
//
//   业务域          请求类            响应类           测试目录
//   RPC 远程调用    RpcRequest        RpcResponse      test1 / test2
//   主题发布订阅    TopicRequest      TopicResponse    test3
//   服务注册发现    ServiceRequest    ServiceResponse  test2
//
// 【一条消息的完整生命周期】
//
//   发送端（以 RpcCaller 为例）：
//     1. MessageFactory::create<RpcRequest>()  创建空消息对象
//     2. setMethod / setParams / setId / setMType  填充业务字段与元数据
//     3. conn->send(msg)  →  LVProtocol::serialize()
//        a) msg->serialize() 将 _body 转为 JSON 字符串（本文件）
//        b) 拼接二进制报文：Len | mtype | idlen | rid | body
//
//   接收端（以 RpcRouter 为例）：
//     1. LVProtocol::onMessage() 从 TCP 缓冲区解析二进制报文
//     2. MessageFactory::create(mtype)  按类型创建空对象
//     3. msg->unserialize(body)  将 JSON 字符串填入 _body（本文件）
//     4. msg->setId / setMType  恢复协议头元数据
//     5. Dispatcher::onMessage()  按 mtype 路由到业务 Handler
//
//   LV 协议二进制格式（net.hpp LVProtocol）：
//     |--Len(4B)--|--mtype(4B)--|--idlen(4B)--|--rid(idlen B)--|--body(JSON)--|
//     · Len = mtype + idlen + rid + body 的总字节数（不含 Len 自身）
//     · rid 由 Requestor 用 UUID 生成，响应沿用请求的 rid 以便匹配
//
// 【类继承体系】
//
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
//
// 【MType ↔ 消息类】（MessageFactory::create 使用）：
//   REQ_RPC / RSP_RPC         → RpcRequest / RpcResponse
//   REQ_TOPIC / RSP_TOPIC     → TopicRequest / TopicResponse
//   REQ_SERVICE / RSP_SERVICE → ServiceRequest / ServiceResponse
//
// 【check() 说明】
//   各子类重写 check() 校验 _body 中 JSON 字段是否齐全、类型是否正确。
//   网络层（LVProtocol）反序列化后不会自动调用 check()；
//   业务 Handler 可自行调用，也可依赖自身的业务校验逻辑。
//   序列化/反序列化 round-trip 测试见 common/test.cpp。

#pragma once
#include "detail.hpp"
#include "fields.hpp"
#include "abstract.hpp"

namespace rpc
{

    // Provider 的网络地址：<IP, Port>
    // ServiceRequest / ServiceResponse 中 host 字段的 C++ 表示形式
    typedef std::pair<std::string, int> Address;

    // -------------------------------------------------------------------------
    // JsonMessage —— JSON 消息基类
    //
    // 所有消息 Body 均为 Json::Value 对象，通过 detail.hpp 的 JSON 工具类
    // 与 string 互转。子类只需操作 _body 中的字段，不必重复实现序列化逻辑。
    // -------------------------------------------------------------------------
    class JsonMessage : public BaseMessage
    {
    public:
        using ptr = std::shared_ptr<JsonMessage>;

        // 将 _body（Json::Value）序列化为 JSON 字符串，作为 LV 协议的 body 段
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

        // 将 LV 协议 body 段的 JSON 字符串反序列化到 _body
        virtual bool unserialize(const std::string &msg) override
        {
            return JSON::unserialize(msg, _body);
        }

    protected:
        Json::Value _body; // 消息 JSON 正文
    };

    // -------------------------------------------------------------------------
    // JsonRequest —— 请求类消息标记父类
    //
    // 本身不定义 check()，由 RpcRequest / TopicRequest / ServiceRequest 各自实现。
    // 主要作用：类型约束 —— Dispatcher 注册 Handler 时可指定 CallbackT<JsonRequest>，
    // 以及业务代码中区分「请求」与「响应」消息。
    // -------------------------------------------------------------------------
    class JsonRequest : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonRequest>;
    };

    // -------------------------------------------------------------------------
    // JsonResponse —— 响应类消息公共父类
    //
    // 所有响应 Body 都包含 rcode 字段（RCode 枚举，0 = 成功）。
    // 子类在此基础上增加业务字段（如 RpcResponse::result）。
    // 客户端收到响应后应先判断 rcode() == RCode::RCODE_OK，再读取业务数据。
    // -------------------------------------------------------------------------
    class JsonResponse : public JsonMessage
    {
    public:
        using ptr = std::shared_ptr<JsonResponse>;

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
        virtual RCode rcode() { return (RCode)_body[KEY_RCODE].asInt(); }
        virtual void setRCode(RCode rcode) { _body[KEY_RCODE] = (int)rcode; }
    };

    // -------------------------------------------------------------------------
    // RpcRequest —— RPC 调用请求（MType::REQ_RPC）
    //
    // JSON Body 示例：
    //   { "method": "Add", "parameters": { "num1": 1, "num2": 2 } }
    //
    // 字段说明（KEY_* 定义见 fields.hpp）：
    //   method     —— 要调用的 RPC 方法名（服务端 RpcRouter 据此查找回调）
    //   parameters —— 参数对象，键名需与服务端方法签名一致
    //
    // 使用模块：client::RpcCaller 构造并发送；server::RpcRouter 接收并处理
    // 对应测试：test1 / test2 的 Add 方法调用
    // -------------------------------------------------------------------------
    class RpcRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<RpcRequest>;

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
        std::string method() { return _body[KEY_METHOD].asString(); }
        void setMethod(const std::string &method_name) { _body[KEY_METHOD] = method_name; }
        Json::Value params() { return _body[KEY_PARAMS]; }
        void setParams(const Json::Value &params) { _body[KEY_PARAMS] = params; }
    };

    // -------------------------------------------------------------------------
    // TopicRequest —— 主题操作请求（MType::REQ_TOPIC）
    //
    // JSON Body 示例：
    //   订阅：{ "topic_key": "news", "optype": 2 }
    //   发布：{ "topic_key": "news", "optype": 4, "topic_msg": "hello" }
    //   （optype 整型值对应 TopicOptype 枚举，见 fields.hpp）
    //
    // 两种使用场景：
    //   1. 客户端 → 服务端：create / subscribe / publish 等操作请求
    //   2. 服务端 → 订阅者：pushMessage 转发发布消息（optype = TOPIC_PUBLISH）
    //
    // 使用模块：client/server::TopicManager
    // 对应测试：test3
    // -------------------------------------------------------------------------
    class TopicRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<TopicRequest>;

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
            if (_body[KEY_OPTYPE].asInt() == (int)TopicOptype::TOPIC_PUBLISH &&
                (_body[KEY_TOPIC_MSG].isNull() == true || _body[KEY_TOPIC_MSG].isString() == false))
            {
                ELOG("主题消息发布请求中没有消息内容字段或消息内容类型错误！");
                return false;
            }
            return true;
        }

        std::string topicKey() { return _body[KEY_TOPIC_KEY].asString(); }
        void setTopicKey(const std::string &key) { _body[KEY_TOPIC_KEY] = key; }
        TopicOptype optype() { return (TopicOptype)_body[KEY_OPTYPE].asInt(); }
        void setOptype(TopicOptype optype) { _body[KEY_OPTYPE] = (int)optype; }
        std::string topicMsg() { return _body[KEY_TOPIC_MSG].asString(); }
        void setTopicMsg(const std::string &msg) { _body[KEY_TOPIC_MSG] = msg; }
    };

    // -------------------------------------------------------------------------
    // ServiceRequest —— 服务注册/发现/上下线请求（MType::REQ_SERVICE）
    //
    // JSON Body 示例：
    //   注册：{ "method": "Add", "optype": 0,
    //           "host": { "ip": "127.0.0.1", "port": 9000 } }
    //   发现：{ "method": "Add", "optype": 1 }   // 发现时 host 可省略
    //   上下线通知：{ "method": "Add", "optype": 2/3, "host": { ... } }
    //
    // optype 不同，字段要求不同（check() 中有分支校验）：
    //   · SERVICE_REGISTRY (0)  —— Provider 注册，需 method + host
    //   · SERVICE_DISCOVER (1)  —— Discoverer 查询，只需 method
    //   · SERVICE_ONLINE (2) / SERVICE_OFFLINE (3) —— 注册中心推送给 Discoverer
    //
    // 使用模块：client::Provider / Discoverer；server::PDManager
    // 对应测试：test2
    // -------------------------------------------------------------------------
    class ServiceRequest : public JsonRequest
    {
    public:
        using ptr = std::shared_ptr<ServiceRequest>;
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
            // 除 SERVICE_DISCOVER 外，其余操作都需要 host 字段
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

        std::string method() { return _body[KEY_METHOD].asString(); }
        void setMethod(const std::string &name) { _body[KEY_METHOD] = name; }
        ServiceOptype optype() { return (ServiceOptype)_body[KEY_OPTYPE].asInt(); }
        void setOptype(ServiceOptype optype) { _body[KEY_OPTYPE] = (int)optype; }

        // 从 JSON host 对象 { ip, port } 解析为 Address
        Address host()
        {
            Address addr;
            addr.first = _body[KEY_HOST][KEY_HOST_IP].asString();
            addr.second = _body[KEY_HOST][KEY_HOST_PORT].asInt();
            return addr;
        }
        void setHost(const Address &host)
        {
            Json::Value val;
            val[KEY_HOST_IP] = host.first;
            val[KEY_HOST_PORT] = host.second;
            _body[KEY_HOST] = val; // 单个 Provider 地址，写入 JSON 对象
        }
    };

    // -------------------------------------------------------------------------
    // RpcResponse —— RPC 调用响应（MType::RSP_RPC）
    //
    // JSON Body 示例：
    //   成功：{ "rcode": 0, "result": 3 }
    //   失败：{ "rcode": 6, "result": null }   // rcode 见 fields.hpp RCode 枚举
    //
    // 使用模块：server::RpcRouter 构造响应；client::RpcCaller 读取 result
    // -------------------------------------------------------------------------
    class RpcResponse : public JsonResponse
    {
    public:
        using ptr = std ::shared_ptr<RpcResponse>;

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

        Json::Value result() { return _body[KEY_RESULT]; }
        void setResult(const Json::Value &result) { _body[KEY_RESULT] = result; }
    };

    // -------------------------------------------------------------------------
    // TopicResponse —— 主题操作响应（MType::RSP_TOPIC）
    //
    // JSON Body 示例：{ "rcode": 0 }
    // 仅含状态码，无额外业务字段；check() 继承自 JsonResponse
    //
    // 使用模块：server::TopicManager 回复 create/subscribe/publish 等操作结果
    // -------------------------------------------------------------------------
    class TopicResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<TopicResponse>;
    };

    // -------------------------------------------------------------------------
    // ServiceResponse —— 服务注册/发现响应（MType::RSP_SERVICE）
    //
    // JSON Body 示例：
    //   注册响应：{ "rcode": 0, "optype": 0 }
    //   发现响应：{ "rcode": 0, "optype": 1, "method": "Add",
    //               "host": [ { "ip": "127.0.0.1", "port": 9000 },
    //                         { "ip": "127.0.0.1", "port": 9001 } ] }
    //
    // host 字段语义因 optype 而异：
    //   · 注册/上下线响应 —— 通常不含 host 或 host 为空
    //   · 发现响应 —— host 为 Provider 地址数组（check() 强制校验）
    //
    // 使用模块：server::PDManager；client::Provider / Discoverer
    // -------------------------------------------------------------------------
    class ServiceResponse : public JsonResponse
    {
    public:
        using ptr = std::shared_ptr<ServiceResponse>;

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
            // 服务发现响应必须包含 method 和 host 数组
            if (_body[KEY_OPTYPE].asInt() == (int)(ServiceOptype::SERVICE_DISCOVER) &&
                (_body[KEY_METHOD].isNull() == true || _body[KEY_METHOD].isString() == false ||
                 _body[KEY_HOST].isNull() == true || _body[KEY_HOST].isArray() == false))
            {
                ELOG("服务发现响应中响应信息字段错误！");
                return false;
            }
            return true;
        }

        ServiceOptype optype() { return (ServiceOptype)_body[KEY_OPTYPE].asInt(); }
        void setOptype(ServiceOptype optype) { _body[KEY_OPTYPE] = (int)optype; }
        std::string method() { return _body[KEY_METHOD].asString(); }
        void setMethod(const std::string &method) { _body[KEY_METHOD] = method; }

        // 服务发现响应：设置 Provider 地址列表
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

        // 服务发现响应：读取 Provider 地址列表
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

     // -------------------------------------------------------------------------
    // MessageFactory —— 消息对象工厂
    //
    // 两种创建方式：
    //
    //   1. create(MType) —— 接收端（反序列化路径）
    //      LVProtocol::onMessage 从协议头读出 mtype 后，创建对应类型的空消息，
    //      再调用 unserialize(body) 填充 _body。
    //
    //   2. create<T>(args...) —— 发送端（业务构造路径）
    //      业务代码直接创建具体类型并填充字段，例如：
    //        auto req = MessageFactory::create<RpcRequest>();
    //        req->setMethod("Add");
    //        req->setParams(params);
    //        req->setId(UUID::uuid());
    //        req->setMType(MType::REQ_RPC);
    // -------------------------------------------------------------------------
    class MessageFactory
    {
    public:
        // 按消息类型创建空对象（body 为空 Json 对象），供反序列化使用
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
        
        // 泛型工厂：直接创建指定子类，支持完美转发构造参数
        template <typename T, typename... Args>
        static std::shared_ptr<T> create(Args &&...args)
        {
            return std::make_shared<T>(std::forward<Args>(args)...);
        }
    };
}