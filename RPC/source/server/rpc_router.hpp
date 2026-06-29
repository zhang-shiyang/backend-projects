#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"

namespace rpc
{
    namespace server
    {
        // VType —— Json::Value 类型枚举
        // 用于RPC方法参数、返回值运行时类型合法性校验
        enum class VType
        {
            BOOL = 0, // 布尔类型
            INTEGRAL, // 整数类型（isIntegral()，含有符号/无符号整型）
            NUMERIC,  // 数值类型（isNumeric()，整数+浮点数）
            STRING,   // 字符串类型
            ARRAY,    // JSON数组
            OBJECT    // JSON对象
        };

        // ServiceDescribe —— 单个RPC方法元数据封装 + 业务回调载体
        class ServiceDescribe
        {
        public:
            using ptr = std::shared_ptr<ServiceDescribe>;

            // RPC业务回调类型：入参JSON，输出结果JSON
            using ServiceCallback = std::function<void(const Json::Value &, Json::Value &)>;
            // 参数描述：参数名 + 参数预期类型
            using ParamsDescribe = std::pair<std::string, VType>;

            // 构造RPC方法描述对象
            // :mname 方法名  desc 参数描述数组  vtype 返回值类型  handler 业务处理回调函数
            ServiceDescribe(std::string &&mname, std::vector<ParamsDescribe> &&desc,
                            VType vtype, ServiceCallback &&handler)
                : _method_name(std::move(mname)),
                  _callback(std::move(handler)),
                  _params_desc(std::move(desc)),
                  _return_type(vtype)
            {
            }

            // 获取当前方法名
            const std::string &method()
            {
                return _method_name;
            }

            // 对RPC请求参数做完整性+类型校验
            bool paramCheck(const Json::Value &params)
            {
                for (auto &desc : _params_desc)
                {
                    // 检查参数字段是否存在
                    if (params.isMember(desc.first) == false)
                    {
                        ELOG("参数字段完整性校验失败！%s 字段缺失！", desc.first.c_str());
                        return false;
                    }
                    // 检查参数类型是否匹配声明
                    if (check(desc.second, params[desc.first]) == false)
                    {
                        ELOG("%s 参数类型校验失败！", desc.first.c_str());
                        return false;
                    }
                }
                return true;
            }

            // 执行业务回调，并校验返回值类型是否符合定义   :params 入参JSON   result 输出返回值JSON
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
            // 校验返回值类型是否匹配声明的返回类型
            bool rtypeCheck(const Json::Value &val)
            {
                return check(_return_type, val);
            }

            // 通用类型匹配判断：判断Json::Value实际类型是否等于预期VType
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
            std::string _method_name;                 // RPC方法名称
            ServiceCallback _callback;                // 用户业务处理回调函数
            std::vector<ParamsDescribe> _params_desc; // 参数列表：参数名+预期类型
            VType _return_type;                       // 方法返回值预期类型
        };

        // SDescribeFactory —— ServiceDescribe建造者模式构造器
        // 解决ServiceDescribe构造函数参数过多问题，支持链式分步配置，最后build生成对象
        class SDescribeFactory
        {
        public:
            // 设置方法名
            void setMethodName(const std::string &name)
            {
                _method_name = name;
            }
            // 设置返回值类型
            void setReturnType(VType vtype)
            {
                _return_type = vtype;
            }
            // 追加一个参数描述（参数名+类型）
            void setParamsDesc(const std::string &pname, VType vtype)
            {
                _params_desc.push_back(ServiceDescribe::ParamsDescribe(pname, vtype));
            }
            // 设置业务回调函数
            void setCallback(const ServiceDescribe::ServiceCallback &cb)
            {
                _callback = cb;
            }
            // 组装所有配置，生成最终ServiceDescribe对象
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

        // ServiceManager —— RPC方法注册表（线程安全）
        // 以方法名为key，管理所有注册的ServiceDescribe对象
        // 增、删、查操作均加互斥锁，支持多线程并发访问
        class ServiceManager
        {
        public:
            using ptr = std::shared_ptr<ServiceManager>;

            // 注册一个RPC方法
            void insert(const ServiceDescribe::ptr &desc)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _services.insert(std::make_pair(desc->method(), desc));
            }

            // 根据方法名查找已注册方法描述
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

            // 根据方法名注销RPC方法
            void remove(const std::string &method_name)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _services.erase(method_name);
            }

        private:
            std::mutex _mutex;                                               // 注册表读写互斥锁
            std::unordered_map<std::string, ServiceDescribe::ptr> _services; // 方法名 → 方法描述映射表
        };

        /// RpcRouter —— RPC请求路由核心处理器
        // 注册到Dispatcher，作为REQ_RPC类型消息的统一处理入口
        // 完整处理流程：查找方法 → 参数校验 → 执行业务回调 → 返回值校验 → 构造响应发送
        // 各阶段对应不同错误码：
        //   找不到方法     → RCODE_NOT_FOUNT_SERVICE
        //   参数校验失败   → RCODE_INVALD_PARAMS
        //   返回值类型异常 → RCODE_INTERNAL_ERROR
        //   全部正常       → RCODE_OK + 业务结果
        class RpcRouter
        {
        public:
            using ptr = std::shared_ptr<RpcRouter>;

            RpcRouter() : _service_manager(std::make_shared<ServiceManager>()) {}

            // RPC请求分发入口，由Dispatcher回调触发
            // :conn 请求所属客户端连接   request 解析完成的RPC请求报文
            void onRpcRequest(const BaseConnection::ptr &conn, RpcRequest::ptr &request)
            {
                // 1. 根据方法名查询是否存在注册服务
                auto service = _service_manager->select(request->method());
                if (service.get() == nullptr)
                {
                    ELOG("%s 服务未找到！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_NOT_FOUNT_SERVICE);
                }
                // 2. 校验请求参数完整性与类型
                if (service->paramCheck(request->params()) == false)
                {
                    ELOG("%s 服务参数校验失败！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_INVALD_PARAMS);
                }
                // 3. 执行业务回调，并校验返回值类型合法性
                Json::Value result;
                bool ret = service->call(request->params(), result);
                if (ret == false)
                {
                    ELOG("%s 服务参数校验失败！", request->method().c_str());
                    return response(conn, request, Json::Value(), RCode::RCODE_INTERNAL_ERROR);
                }
                // 4. 校验全部通过，构造成功响应发送
                return response(conn, request, result, RCode::RCODE_OK);
            }

            // 外部注册RPC方法入口，转发至服务管理器
            void registerMethod(const ServiceDescribe::ptr &service)
            {
                return _service_manager->insert(service);
            }

        private:
            // 统一构造RPC响应报文并发送
            // :conn 客户端连接  req 原始RPC请求（用于复用rid） res 业务返回结果JSON   rcode 处理状态码
            void response(const BaseConnection::ptr &conn, const RpcRequest::ptr &req, const Json::Value &res, RCode rcode)
            {
                auto msg = MessageFactory::create<RpcResponse>();
                msg->setId(req->rid()); // 响应复用请求RID
                msg->setMType(rpc::MType::RSP_RPC);
                msg->setRCode(rcode);
                msg->setResult(res);
                conn->send(msg);
            }

        private:
            ServiceManager::ptr _service_manager; // RPC方法注册表实例
        };
    }
}