#include "../common/dispatcher.hpp"
#include "requestor.hpp"
#include "rpc_caller.hpp"
#include "rpc_registry.hpp"
#include"rpc_topic.hpp"

namespace rpc
{
    namespace client
    {   
        // =========================================================================
        // rpc_client.hpp —— 客户端门面层（四种 Client 的组装与对外 API）
        //
        // 【在框架中的位置】
        //
        //   本文件是 client 侧的「胶水层」，与 server/rpc_server.hpp 对称：
        //
        //     Requestor / RpcCaller / Provider / Discoverer / TopicManager
        //         ↓ 组装
        //     RegistryClient / DiscoveryClient / RpcClient / TopicClient
        //         ↓ 使用
        //     test1/test2/test3 的 main 函数
        //
        // 【四个 Client 与测试用例】
        //
        //   类               测试        连接目标              职责
        //   ─────────────────────────────────────────────────────────────────
        //   RegistryClient   test2       注册中心 8080         Provider 注册
        //   DiscoveryClient  test2       注册中心 8080         服务发现 + 收推送
        //   RpcClient        test1/test2 Provider 或经发现   RPC 调用
        //   TopicClient      test3       主题服务 7070         发布订阅
        //
        // 【统一构造模式】
        //
        //   1. 创建 Requestor + Dispatcher + 业务模块
        //   2. registerHandler 注册 RSP_* / REQ_* 回调
        //   3. ClientFactory::create → setMessageCallback → connect
        // =========================================================================

        // -------------------------------------------------------------------------
        // RegistryClient —— 注册中心客户端（供 RpcServer 注册 Provider）
        //
        // RpcServer(enableRegistry=true) 构造时创建，向注册中心注册 method + host。
        //
        // Dispatcher 注册：
        //   RSP_SERVICE → Requestor::onResponse
        // -------------------------------------------------------------------------
        class RegistryClient
        {
        public:
            using ptr = std::shared_ptr<RegistryClient>;

            RegistryClient(const std::string &ip, int port)
                : _requestor(std::make_shared<Requestor>()),
                  _provider(std::make_shared<client::Provider>(_requestor)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

            // 向外提供的服务注册接口
            bool registryMethod(const std::string &method, const Address &host)
            {
                return _provider->registryMethod(_client->connection(), method, host);
            }

        private:
            Requestor::ptr _requestor; // 同步等待注册响应
            client::Provider::ptr _provider; // 发 SERVICE_REGISTRY
            Dispatcher::ptr _dispatcher; // 消息路由
            BaseClient::ptr _client; // 与注册中心的长连接
        };

        // -------------------------------------------------------------------------
        // DiscoveryClient —— 服务发现客户端（供 RpcClient 查询 Provider）
        //
        // Dispatcher 注册：
        //   RSP_SERVICE → Requestor::onResponse（发现请求的同步响应）
        //   REQ_SERVICE → Discoverer::onServiceRequest（上下线推送）
        // -------------------------------------------------------------------------
        class DiscoveryClient
        {
        public:
            using ptr = std::shared_ptr<DiscoveryClient>;
            DiscoveryClient(const std::string &ip, int port, const Discoverer::OfflineCallback &cb)
                : _requestor(std::make_shared<Requestor>()),
                  _discoverer(std::make_shared<client::Discoverer>(_requestor, cb)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                auto req_cb = std::bind(&client::Discoverer::onServiceRequest, _discoverer.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<ServiceRequest>(MType::REQ_SERVICE, req_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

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
        // RpcClient —— RPC 调用客户端（test1 直连 / test2 服务发现）
        //
        // enableDiscovery=false（test1）：ip:port 即 RpcServer 地址，单连接直连
        // enableDiscovery=true （test2）：ip:port 是注册中心，经发现拿到 Provider 再连接
        //
        // call 流程：
        //   getClient(method) → 发现/取连接 → RpcCaller::call
        //
        // Dispatcher 注册（直连模式）：
        //   RSP_RPC → Requestor::onResponse
        // -------------------------------------------------------------------------
        class RpcClient
        {
        public:
            using ptr = std::shared_ptr<RpcClient>;

            RpcClient(bool enableDiscovery, const std::string &ip, int port)
                : _enableDiscovery(enableDiscovery),
                  _requestor(std::make_shared<Requestor>()),
                  _dispatcher(std::make_shared<Dispatcher>()),
                  _caller(std::make_shared<rpc::client::RpcCaller>(_requestor))
            {
                auto rsp_cb = std::bind(&client::Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_RPC, rsp_cb);

                if (_enableDiscovery)
                {
                    auto offline_cb = std::bind(&RpcClient::delClient, this, std::placeholders::_1);
                    _discovery_client = std::make_shared<DiscoveryClient>(ip, port, offline_cb);
                }
                else
                {
                    auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                    _rpc_client = ClientFactory::create(ip, port);
                    _rpc_client->setMessageCallback(message_cb);
                    _rpc_client->connect();
                }
            }

            // 同步 RPC 调用
            bool call(const std::string &method, const Json::Value &params, Json::Value &result)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                return _caller->call(client->connection(), method, params, result);
            }

            // 异步 future RPC 调用
            bool call(const std::string &method, const Json::Value &params, RpcCaller::JsonAsyncResponse &result)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                return _caller->call(client->connection(), method, params, result);
            }

            // 回调 RPC 调用
            bool call(const std::string &method, const Json::Value &params, const RpcCaller::JsonResponseCallback &cb)
            {
                BaseClient::ptr client = getClient(method);
                if (client.get() == nullptr)
                {
                    return false;
                }
                // 3. 通过客户端连接，发送rpc请求
                return _caller->call(client->connection(), method, params, cb);
            }

        private:
            // 创建到 Provider 的新连接并加入连接池
            BaseClient::ptr newClient(const Address &host)
            {
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                auto client = ClientFactory::create(host.first, host.second);
                client->setMessageCallback(message_cb);
                client->connect();
                putClient(host, client);
                return client;
            }

            // 从连接池按地址查找已建立的 Provider 连接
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

            // 按 method 获取可用的 BaseClient（发现模式 or 直连模式）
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
                    client = _rpc_client;
                }
                return client;
            }

            // 将 Provider 连接放入连接池（key = Address）
            void putClient(const Address &host, BaseClient::ptr &client)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients.insert(std::make_pair(host, client));
            }

            // Provider 下线时从连接池移除（Discoverer 的 OfflineCallback 触发）
            void delClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients.erase(host);
            }

        private:
            // Address 的哈希 functor，供 unordered_map 使用（ip + port 拼接后 hash）
            struct AddressHash
            {
                size_t operator()(const Address &host) const
                {
                    std::string addr = host.first + std::to_string(host.second);
                    return std::hash<std::string>{}(addr);
                }
            };

            bool _enableDiscovery; // 是否经注册中心发现 Provider
            DiscoveryClient::ptr _discovery_client; // 服务发现客户端（仅 enableDiscovery 时创建）
            Requestor::ptr _requestor; // RPC 响应匹配
            RpcCaller::ptr _caller; // 构造 RpcRequest、解析 result
            Dispatcher::ptr _dispatcher; // 消息路由（直连模式收 RSP_RPC）
            BaseClient::ptr _rpc_client; // 直连模式：唯一的 Provider 连接
            std::mutex _mutex; // 保护 _rpc_clients
            //<"127.0.0.1:8080", client1>
            std::unordered_map<Address, BaseClient::ptr, AddressHash> _rpc_clients; // 发现模式：Provider 连接池
        };

        // -------------------------------------------------------------------------
        // TopicClient —— 主题发布/订阅客户端（test3）
        //
        // Dispatcher 注册：
        //   RSP_TOPIC → Requestor::onResponse（操作类请求响应）
        //   REQ_TOPIC → TopicManager::onPublish（服务端推送）
        // -------------------------------------------------------------------------
        class TopicClient
        {
        public:
            TopicClient(const std::string&ip,int port):
            _requestor(std::make_shared<Requestor>()),
            _dispatcher(std::make_shared<Dispatcher>()),
            _topic_manager(std::make_shared<TopicManager>(_requestor))
            {
                auto rsp_cb = std::bind(&Requestor::onResponse, _requestor.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_TOPIC, rsp_cb);

                auto msg_cb = std::bind(&TopicManager::onPublish, _topic_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType:: REQ_TOPIC, msg_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _rpc_client = ClientFactory::create(ip, port);
                _rpc_client->setMessageCallback(message_cb);
                _rpc_client->connect();
            }

            bool create(const std::string& key)
            {
                return _topic_manager->create(_rpc_client->connection(), key);
            }

            bool remove(const std::string& key)
            {
                return _topic_manager->remove(_rpc_client->connection(), key);
            }

            bool subscribe(const std::string &key, const TopicManager::SubCallback &cb)
            {
                return _topic_manager->subscribe(_rpc_client->connection(), key, cb);
            }

            bool cancel(const std::string& key)
            {
                return _topic_manager->cancel(_rpc_client->connection(), key);
            }

            bool publish(const std::string& key,const std::string& msg)
            {
                return _topic_manager->publish(_rpc_client->connection(), key, msg);
            }

            void shutdown()
            {
                _rpc_client->shutdown();
            }

        private:
            Requestor::ptr _requestor; // 操作类请求的响应匹配
            TopicManager::ptr _topic_manager; // 主题业务逻辑
            Dispatcher::ptr _dispatcher; // 消息路由
            BaseClient::ptr _rpc_client; // 与 TopicServer 的长连接
        };
    }
}