#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"

// =========================================================================
// rpc_router.hpp —— RPC 服务端路由与业务调度（test1 / test2 核心）
//
// 【在框架中的位置】
//
//   common 层     → RpcRequest / RpcResponse 消息定义
//   dispatcher    → 按 MType::REQ_RPC 将请求转发到本文件 RpcRouter::onRpcRequest
//   rpc_router.hpp → 本文件：方法注册表 + 参数校验 + 业务回调 + 组织响应
//   rpc_server.hpp → RpcServer 持有 RpcRouter，对外暴露 registerMethod / start
//
// 【本文件四个类】
//
//   VType            → Json::Value 类型枚举（参数/返回值校验用）
//   ServiceDescribe  → 单个 RPC 方法的完整描述（名、参数、返回值、回调）
//   SDescribeFactory → ServiceDescribe 的 Builder 工厂
//   ServiceManager   → method 名称 → ServiceDescribe 的注册表
//   RpcRouter        → 请求处理入口：查表 → 校验 → 调用 → 响应
//
// 【一条 RPC 请求的服务端处理链】
//
//   客户端 RpcCaller 发送 RpcRequest（method="Add", parameters={num1,num2}）
//     → LVProtocol 解析 → Dispatcher::onMessage
//     → RpcRouter::onRpcRequest(conn, request)
//       1. ServiceManager::select(method)     查找已注册方法
//       2. ServiceDescribe::paramCheck()      校验 parameters 字段
//       3. ServiceDescribe::call()            执行业务回调，校验返回值类型
//       4. response()                         构造 RpcResponse，rid 原样带回
//     → conn->send → 客户端 Requestor 用 rid 匹配响应
//
// 【业务方注册 RPC 方法的方式】（见 test1/test_server.cpp）
//
//   SDescribeFactory factory;
//   factory.setMethodName("Add");
//   factory.setParamsDesc("num1", VType::INTEGRAL);
//   factory.setParamsDesc("num2", VType::INTEGRAL);
//   factory.setReturnType(VType::INTEGRAL);
//   factory.setCallback(Add);          // void Add(const Json::Value& req, Json::Value& rsp)
//   server.registerMethod(factory.build());
// =========================================================================

namespace rpc
{
    namespace server
    {
        // -------------------------------------------------------------------------
        // VType —— Json::Value 类型描述（用于参数与返回值的运行时校验）
        //
        // ServiceDescribe 在 paramCheck / rtypeCheck 中据此判断 JSON 字段类型是否匹配。
        // 注意：SIRING 为源码中的拼写（意为 STRING），与 Json::Value::isString() 对应。
        // -------------------------------------------------------------------------
        enum class VType
        {
            BOOL = 0,
            INTEGRAL, // isIntegral()：int / uint 等整数
            NUMERIC,  // isNumeric()：含整数和浮点
            STRING,   // isString()
            ARRAY,    // isArray()
            OBJECT    // isObject()
        };

        // -------------------------------------------------------------------------
        // ServiceDescribe —— 单个 RPC 方法的元数据 + 业务回调
        //
        // 描述一个可远程调用的方法，包含：
        //   _method_name  —— 方法名（对应 RpcRequest 的 KEY_METHOD）
        //   _params_desc  —— 参数名与类型的列表，用于 paramCheck
        //   _return_type  —— 返回值期望类型，call() 后用于 rtypeCheck
        //   _callback     —— 实际业务函数：void(const Json::Value& params, Json::Value& result)
        //
        // 业务回调只需读写 Json::Value，无需关心网络与消息封装。
        // -------------------------------------------------------------------------
        class ServiceDescribe
        {
        public:
            using ptr = std::shared_ptr<ServiceDescribe>;
            using ServiceCallback = std::function<void(const Json::Value &, Json::Value &)>;
            using ParamsDescribe = std::pair<std::string, VType>;

            ServiceDescribe(std::string &&mname, std::vector<ParamsDescribe> &&desc,
                            VType vtype, ServiceCallback &&handler)
                : _method_name(std::move(mname)),
                  _callback(std::move(handler)),
                  _params_desc(std::move(desc)),
                  _return_type(vtype)
            {
            }
            const std::string &method()
            {
                return _method_name;
            }
            // 校验 RpcRequest::params()：每个声明的参数名必须存在且类型匹配
            bool paramCheck(const Json::Value &params)
            {
                for (auto &desc : _params_desc)
                {
                    if (params.isMember(desc.first) == false)
                    {
                        ELOG("参数字段完整性校验失败！%s 字段缺失！", desc.first.c_str());
                        return false;
                    }
                    if (check(desc.second, params[desc.first]) == false)
                    {
                        ELOG("%s 参数类型校验失败！", desc.first.c_str());
                        return false;
                    }
                }
                return true;
            }

            // 调用业务回调，并校验回调写入的 result 类型是否符合 _return_type
            bool call(const Json::Value &params, Json::Value &result)
            {
                _callback(params, result);
                if (rtypeCheck(result) == false)
                {
                    ELOG("回调处理函数中的响应消息校验缺少！");
                    return false;
                }
                return true;
            }

        private:
            bool rtypeCheck(const Json::Value &val)
            {
                return check(_return_type, val);
            }

            bool check(VType vtype, const Json::Value &val)
            {
                switch (vtype)
                {
                case VType::BOOL:
                    return val.isBool();
                case VType::INTEGRAL:
                    return val.isIntegral();
                case VType::NUMERIC:
                    return val.isNumeric();
                case VType::STRING:
                    return val.isString();
                case VType::ARRAY:
                    return val.isArray();
                case VType::OBJECT:
                    return val.isObject();
                }
                return false;
            }

        private:
            std::string _method_name;
            ServiceCallback _callback;
            std::vector<ParamsDescribe> _params_desc;
            VType _return_type;
        };

        // -------------------------------------------------------------------------
        // SDescribeFactory —— ServiceDescribe 的 Builder（链式配置后 build()）
        //
        // 避免 ServiceDescribe 构造函数参数过多，业务代码按步骤设置后一次性构建。
        // -------------------------------------------------------------------------
        class SDescribeFactory
        {
        public:
            void setMethodName(const std::string &name) { _method_name = name; }
            void setReturnType(VType vtype) { _return_type = vtype; }
            void setParamsDesc(const std::string &pname, VType vtype)
            {
                _params_desc.push_back(ServiceDescribe::ParamsDescribe(pname, vtype));
            }
            void setCallback(const ServiceDescribe::ServiceCallback &cb)
            {
                _callback = cb;
            }
            ServiceDescribe::ptr build()
            {
                return std::make_shared<ServiceDescribe>(std::move(_method_name),
                                                         std::move(_params_desc), _return_type, std::move(_callback));
            }

        private:
            std::string _method_name;
            ServiceDescribe::ServiceCallback _callback;   
            std::vector<ServiceDescribe::ParamsDescribe> _params_desc; 
            VType _return_type;  
        };


        // -------------------------------------------------------------------------
        // ServiceManager —— RPC 方法注册表
        //
        // 以 method 名称为 key，存储所有已注册的 ServiceDescribe。
        // 线程安全：insert / select / remove 均加锁。
        // RpcRouter::registerMethod 最终调用 insert。
        // -------------------------------------------------------------------------
        class ServiceManager
        {
        public:
            using ptr = std::shared_ptr<ServiceManager>;

            void insert(const ServiceDescribe::ptr &desc)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _services.insert(std::make_pair(desc->method(), desc));
            }

            ServiceDescribe::ptr select(const std::string &method_name)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _services.find(method_name);
                if (it == _services.end())
                {
                    return ServiceDescribe::ptr();
                }
                return it->second;
            }

            void remove(const std::string &method_name)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _services.erase(method_name);
            }

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, ServiceDescribe::ptr> _services;
        };


        // -------------------------------------------------------------------------
        // RpcRouter —— RPC 请求处理核心
        //
        // 注册到 Dispatcher 的 REQ_RPC Handler（rpc_server.hpp 中 bind onRpcRequest）。
        //
        // onRpcRequest 四步处理与 RCode 对应关系：
        //   找不到方法     → RCODE_NOT_FOUNT_SERVICE
        //   参数校验失败   → RCODE_INVALD_PARAMS
        //   回调/返回值异常 → RCODE_INTERNAL_ERROR
        //   成功           → RCODE_OK + result
        //
        // response() 要点：
        //   · setId(req->rid())  响应沿用请求 rid，供客户端 Requestor 匹配
        //   · setMType(RSP_RPC)  响应类型
        //   · conn->send()       经 LVProtocol 序列化后发回
        // -------------------------------------------------------------------------
        class RpcRouter
        {
        public:
            using ptr = std::shared_ptr<RpcRouter>;
            RpcRouter() : _service_manager(std::make_shared<ServiceManager>()) {}

            // Dispatcher 回调入口：处理一条 RpcRequest
            void onRpcRequest(const BaseConnection::ptr &conn, RpcRequest::ptr &request)
            {
                // 1. 按 method 名查找已注册服务
                auto service = _service_manager->select(request->method());
                if (service.get() == nullptr)
                {
                    ELOG("%s 服务未找到！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_NOT_FOUNT_SERVICE);
                }
                 // 2. 校验 parameters 字段完整性与类型
                if (service->paramCheck(request->params()) == false)
                {
                    ELOG("%s 服务参数校验失败！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_INVALD_PARAMS);
                }
                // 3. 执行业务回调，校验返回值类型
                Json::Value result;
                bool ret = service->call(request->params(), result);
                if (ret == false)
                {
                    ELOG("%s 服务参数校验失败！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_INTERNAL_ERROR);
                }
                // 4. 构造 RpcResponse 并发送
                return response(conn, request, result, RCode::RCODE_OK);
            }

            void registerMethod(const ServiceDescribe::ptr &service)
            {
                return _service_manager->insert(service);
            }

        private:
            // 统一构造并发送 RpcResponse
            void response(const BaseConnection::ptr &conn, const RpcRequest::ptr &req, const Json::Value &res, RCode rcode)
            {
                auto msg = MessageFactory::create<RpcResponse>();
                msg->setId(req->rid());  // 与请求 rid 一致，Requestor 据此匹配
                msg->setMType(rpc::MType::RSP_RPC);
                msg->setRCode(rcode);
                msg->setResult(res);
                conn->send(msg);
            }

        private:
            ServiceManager::ptr _service_manager;
        };
    }
}