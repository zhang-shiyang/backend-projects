#include "../common/dispatcher.hpp"
#include "requestor.hpp"
#include "rpc_caller.hpp"
#include "rpc_registry.hpp"
#include "rpc_topic.hpp"

namespace rpc
{
    namespace client
    {
        // -------------------------------------------------------------------------
        // RegistryClient —— 服务注册专用客户端
        //
        // 用途：RPC服务提供者侧使用，专门对接注册中心，完成本服务方法注册上报
        // 内部组件：网络连接 + 消息分发器 + 请求应答匹配器 + Provider注册逻辑封装
        // 工作流程：
        // 1. 构造时主动建立与注册中心的长连接
        // 2. 外部调用 registryMethod 组装注册报文，发送并同步等待应答
        // 3. 分发器区分处理：RSP_SERVICE 应答交由 Requestor 做RID匹配处理
        // -------------------------------------------------------------------------
        class RegistryClient
        {
        public:
            using ptr = std::shared_ptr<RegistryClient>;

            // 构造注册客户端，自动连接指定地址的注册中心
            // : ip 注册中心IP地址  port 注册中心监听端口
            RegistryClient(const std::string &ip, int port)
                : _requestor(std::make_shared<Requestor>()),
                  _provider(std::make_shared<client::Provider>(_requestor)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                // 注册服务应答处理器：服务注册返回的RSP_SERVICE交由Requestor匹配应答
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                // 底层收到所有消息统一交由分发器路由处理
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

            // 对外注册接口：向注册中心上报一个RPC方法及本机服务地址
            // :method 需要注册的RPC方法名  method 需要注册的RPC方法名
            bool registryMethod(const std::string &method, const Address &host)
            {
                return _provider->registryMethod(_client->connection(), method, host);
            }

        private:
            Requestor::ptr _requestor;       // 请求应答匹配管理器，同步等待注册应答
            client::Provider::ptr _provider; // 封装SERVICE_REGISTRY注册报文收发逻辑
            Dispatcher::ptr _dispatcher;     // 消息类型分发路由
            BaseClient::ptr _client;         // 与注册中心保持的长连接
        };

        // -------------------------------------------------------------------------
        // DiscoveryClient —— 服务发现专用客户端
        //
        // 对接注册中心，两大核心能力：
        // 1. 主动 serviceDiscovery：查询指定方法所有服务节点，本地缓存地址池
        // 2. 被动接收 REQ_SERVICE 上下线推送，实时更新本地节点缓存
        //
        // 分发器注册两条处理逻辑：
        //   RSP_SERVICE → Requestor::onResponse  主动发现请求的同步应答匹配
        //   REQ_SERVICE → Discoverer::onServiceRequest  注册中心主动推送上下线通知
        // -------------------------------------------------------------------------
        class DiscoveryClient
        {
        public:
            using ptr = std::shared_ptr<DiscoveryClient>;

            // 构造服务发现客户端，连接注册中心并注册消息回调
            // :ip 注册中心IP   port 注册中心端口   cb 服务节点下线回调，用于通知上层销毁闲置连接
            DiscoveryClient(const std::string &ip, int port, const Discoverer::OfflineCallback &cb)
                : _requestor(std::make_shared<Requestor>()),
                  _discoverer(std::make_shared<client::Discoverer>(_requestor, cb)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                // 处理主动服务发现的应答报文
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                // 处理注册中心主动推送的服务上下线通知
                auto req_cb = std::bind(&client::Discoverer::onServiceRequest, _discoverer.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<ServiceRequest>(MType::REQ_SERVICE, req_cb);

                // 底层消息入口绑定分发器
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

            // 获取指定方法一个可用服务节点地址（内置本地缓存+轮询负载均衡）
            // :method 待查询RPC方法名  host 出参，选中的服务节点地址
            bool serviceDiscovery(const std::string &method, Address &host)
            {
                return _discoverer->serviceDiscovery(_client->connection(), method, host);
            }

        private:
            Requestor::ptr _requestor;
            client::Discoverer::ptr _discoverer;
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _client; // 与注册中心的长连接
        };

        // -------------------------------------------------------------------------
        // RpcClient —— RPC调用总入口客户端
        // 两种运行模式：
        // 1. 直连模式 enableDiscovery=false：直接连接指定RpcServer，固定单连接调用
        // 2. 服务发现模式 enableDiscovery=true：连接注册中心，动态发现服务节点，维护多连接池
        //
        // 对外提供三套调用风格：同步阻塞 / Future异步 / 回调异步
        // 完整调用链路：call -> getClient -> 获取对应服务连接 -> RpcCaller完成报文收发解析
        //
        // 分发器职责：仅处理RSP_RPC应答，交由Requestor完成RID请求匹配
        // -------------------------------------------------------------------------
        class RpcClient
        {
        public:
            using ptr = std::shared_ptr<RpcClient>;

            // 构造RPC客户端，区分直连/服务发现两种模式
            // :enableDiscovery true=注册中心模式，false=直连RpcServer模式
            // :ip 目标地址 直连=RPC服务IP，发现=注册中心IP
            // :port 目标端口 直连=RPC服务端口，发现=注册中心端口
            RpcClient(bool enableDiscovery, const std::string &ip, int port)
                : _enableDiscovery(enableDiscovery),
                  _requestor(std::make_shared<Requestor>()),
                  _dispatcher(std::make_shared<Dispatcher>()),
                  _caller(std::make_shared<rpc::client::RpcCaller>(_requestor))
            {
                // RPC应答统一交给Requestor做请求匹配
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_RPC, rsp_cb);

                if (_enableDiscovery)
                {
                    // 发现模式：创建服务发现客户端，注册节点下线回调清理连接池
                    auto offline_cb = std::bind(&RpcClient::delClient, this, std::placeholders::_1);
                    _discovery_client = std::make_shared<DiscoveryClient>(ip, port, offline_cb);
                }
                else
                {
                    // 直连模式：直接创建与RPC服务端的长连接
                    auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                    _rpc_client = ClientFactory::create(ip, port);
                    _rpc_client->setMessageCallback(message_cb);
                    _rpc_client->connect();
                }
            }

            // 同步阻塞式RPC调用
            // :method 远程方法名  params 调用入参JSON对象  result 出参，服务返回业务结果JSON
            bool call(const std::string &method, const Json::Value &params, Json::Value &result)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                return _caller->call(client->connection(), method, params, result);
            }

            // Future异步RPC调用，调用线程不阻塞
            // :method 远程方法名  params 调用入参JSON对象  result 出参future对象，后续get()阻塞获取结果
            bool call(const std::string &method, const Json::Value &params, RpcCaller::JsonAsyncResponse &result)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                return _caller->call(client->connection(), method, params, result);
            }

            // 回调式异步RPC调用，应答抵达自动执行用户回调
            // :method 远程方法名  params 调用入参JSON对象  cb 收到正常业务结果后的用户自定义回调
            bool call(const std::string &method, const Json::Value &params, const RpcCaller::JsonResponseCallback &cb)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                return _caller->call(client->connection(), method, params, cb);
            }

        private:
            // 为指定服务节点新建TCP连接，存入连接池
            // :host 服务节点IP+端口
            // return 新建完成的客户端连接对象
            BaseClient::ptr newClient(const Address &host)
            {
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                auto client = ClientFactory::create(host.first, host.second);
                client->setMessageCallback(message_cb);
                client->connect();
                putClient(host, client);
                return client;
            }

            // 根据节点地址从连接池查询已有连接
            // :host 服务节点地址
            // return 存在返回连接，不存在返回空智能指针
            BaseClient::ptr getClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _rpc_clients.find(host);
                if (it == _rpc_clients.end())
                {
                    return BaseClient::ptr();
                }
                return it->second;
            }

            // 根据方法名获取可用连接（区分直连/发现模式）
            // :method 待调用方法名
            BaseClient::ptr getClient(const std::string method)
            {
                BaseClient::ptr client;
                if (_enableDiscovery)
                {
                    Address host;
                    bool ret = _discovery_client->serviceDiscovery(method, host);
                    if (ret == false)
                    {
                        ELOG("当前 %s 服务, 没有找到服务提供者！", method.c_str());
                        return BaseClient::ptr();
                    }
                    client = getClient(host);
                    if (client.get() == nullptr)
                    {
                        client = newClient(host);
                    }
                }
                else
                {
                    // 直连模式固定使用唯一连接
                    client = _rpc_client;
                }
                return client;
            }

            // 将节点连接存入连接池
            // :host 节点地址  client 对应连接对象
            void putClient(const Address &host, BaseClient::ptr &client)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients.insert(std::make_pair(host, client));
            }

            // 服务节点下线回调：从连接池删除对应连接
            // :host 下线节点地址
            void delClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients.erase(host);
            }

        private:
            // Address哈希仿函数，用于unordered_map存储Address键
            struct AddressHash
            {
                size_t operator()(const Address &host) const
                {
                    std::string addr = host.first + std::to_string(host.second);
                    return std::hash<std::string>{}(addr);
                }
            };

            bool _enableDiscovery;                                                  // 开关：直连模式 / 注册中心发现模式
            DiscoveryClient::ptr _discovery_client;                                 // 发现模式专属：注册中心交互客户端
            Requestor::ptr _requestor;                                              // RPC请求应答匹配器
            RpcCaller::ptr _caller;                                                 // RPC报文组装、调用、结果解析封装
            Dispatcher::ptr _dispatcher;                                            // 消息分发路由
            BaseClient::ptr _rpc_client;                                            // 直连模式唯一RPC服务连接
            std::mutex _mutex;                                                      // 连接池容器并发读写锁
            std::unordered_map<Address, BaseClient::ptr, AddressHash> _rpc_clients; // 发现模式：地址->连接池
        };

        // -------------------------------------------------------------------------
        // TopicClient —— 发布订阅模式客户端总入口
        //
        // 对接TopicServer，封装全套主题操作：创建/删除/订阅/取消订阅/发布消息
        // 消息分发两条逻辑：
        //   RSP_TOPIC → Requestor::onResponse  主动操作请求的应答匹配
        //   REQ_TOPIC → TopicManager::onPublish  服务端主动推送消息，触发本地订阅回调
        // -------------------------------------------------------------------------
        class TopicClient
        {
        public:
            // 构造主题客户端，自动连接TopicServer
            // :ip 主题服务端IP  port 主题服务端端口
            TopicClient(const std::string &ip, int port) : _requestor(std::make_shared<Requestor>()),
                                                           _dispatcher(std::make_shared<Dispatcher>()),
                                                           _topic_manager(std::make_shared<TopicManager>(_requestor))
            {
                // 主题操作应答交由Requestor匹配
                auto rsp_cb = std::bind(&Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_TOPIC, rsp_cb);

                // 服务端推送的发布消息交由TopicManager分发到用户订阅回调
                auto msg_cb = std::bind(&TopicManager::onPublish, _topic_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType::REQ_TOPIC, msg_cb);

                // 底层消息入口绑定分发器
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _rpc_client = ClientFactory::create(ip, port);
                _rpc_client->setMessageCallback(message_cb);
                _rpc_client->connect();
            }

            // 创建主题
            // :key 主题名称
            bool create(const std::string &key)
            {
                return _topic_manager->create(_rpc_client->connection(), key);
            }

            // 删除指定主题
            bool remove(const std::string &key)
            {
                return _topic_manager->remove(_rpc_client->connection(), key);
            }

            // 订阅主题，注册消息接收回调
            // :key 主题名称  cb 收到该主题推送消息触发的回调
            bool subscribe(const std::string &key, const TopicManager::SubCallback &cb)
            {
                return _topic_manager->subscribe(_rpc_client->connection(), key, cb);
            }

            // 取消主题订阅
            bool cancel(const std::string &key)
            {
                return _topic_manager->cancel(_rpc_client->connection(), key);
            }

            // 向指定主题发布消息，由服务端广播给所有订阅者
            bool publish(const std::string &key, const std::string &msg)
            {
                return _topic_manager->publish(_rpc_client->connection(), key, msg);
            }

            // 主动关闭与主题服务端连接
            void shutdown()
            {
                _rpc_client->shutdown();
            }

        private:
            Requestor::ptr _requestor;       
            TopicManager::ptr _topic_manager; // 主题业务逻辑封装：订阅管理、收发处理
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _rpc_client;      // 与TopicServer长连接
        };
    }
}