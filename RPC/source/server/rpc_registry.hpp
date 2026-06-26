#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <set>

// =========================================================================
// rpc_registry.hpp —— 服务注册中心服务端（test2 注册发现核心）
//
// 【在框架中的位置】
//
//   client/rpc_registry.hpp  → Provider 发注册、Discoverer 发发现/收通知
//   server/rpc_registry.hpp  → 本文件：注册中心维护 Provider/Discoverer 状态
//   server/rpc_server.hpp    → RegistryServer 持有 PDManager，监听注册中心端口
//
// 【本文件三个类】
//
//   ProviderManager    → 管理「谁提供了什么 RPC 方法」（method → 地址列表）
//   DiscovererManager  → 管理「谁关心什么方法」（用于推送上下线通知）
//   PDManager          → 统一入口：处理 ServiceRequest，协调上述两个 Manager
//
// 【test2 服务注册发现全流程】
//
//   1. RegistryServer 启动（registry_server.cpp，如 8080 端口）
//   2. RpcServer 启动时向注册中心注册（Provider → SERVICE_REGISTRY）
//      PDManager::onServiceRequest → addProvider → onlineNotify
//   3. RpcClient 服务发现（Discoverer → SERVICE_DISCOVER）
//      PDManager → addDiscoverer → discoverResponse 返回 Provider 地址列表
//   4. 新 Provider 上线 → onlineNotify → 向已发现该 method 的客户端推 SERVICE_ONLINE
//   5. Provider 断连 → onConnShutdown → offlineNotify → 推 SERVICE_OFFLINE
//
// 【与客户端的对应关系】
//
//   服务端类              客户端类              消息 optype
//   ─────────────────────────────────────────────────────────────
//   ProviderManager       client::Provider      SERVICE_REGISTRY
//   discoverResponse      client::Discoverer    SERVICE_DISCOVER
//   DiscovererManager     client::Discoverer    SERVICE_ONLINE / OFFLINE
//
// 【Dispatcher 注册】（rpc_server.hpp RegistryServer）
//   registerHandler<ServiceRequest>(REQ_SERVICE, PDManager::onServiceRequest)
// =========================================================================
namespace rpc
{
    namespace server
    {
        // -------------------------------------------------------------------------
        // ProviderManager —— 服务提供者（Provider）注册表
        //
        // 维护两张映射：
        //   _conns     : BaseConnection → Provider   （哪条连接是 Provider）
        //   _providers : method 名 → set<Provider>  （某方法有哪些 Provider 实例）
        //
        // Provider 结构：conn（与注册中心的连接）、host（对外 RPC 地址）、methods（已注册方法列表）
        // 同一连接可多次注册不同 method（RpcServer 每 registerMethod 调一次 registryMethod）。
        // -------------------------------------------------------------------------
        class ProviderManager
        {
        public:
            using ptr = std::shared_ptr<ProviderManager>;
            struct Provider
            {
                using ptr = std::shared_ptr<Provider>;
                std::mutex _mutex;
                BaseConnection::ptr conn;         // 与注册中心的长连接
                Address host;                     // Provider 对外提供 RPC 的 <ip, port>
                std::vector<std::string> methods; // 该 Provider 已注册的方法名列表
                Provider(const BaseConnection::ptr &c, const Address &h) : conn(c), host(h) {}

                void appendMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    methods.emplace_back(method);
                }
            };

            // SERVICE_REGISTRY 时调用：按连接查找或创建 Provider，加入 method 的提供者集合
            void addProvider(const BaseConnection::ptr &c, const Address &h, const std::string &method)
            {
                Provider::ptr provider;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _conns.find(c);
                    if (it != _conns.end())
                    {
                        provider = it->second;
                    }
                    else
                    {
                        provider = std::make_shared<Provider>(c, h);
                        _conns.insert(std::make_pair(c, provider));
                    }
                    auto &providers = _providers[method];
                    providers.insert(provider);
                }
                provider->appendMethod(method);
            }

            // 连接断开前获取 Provider 信息，用于 offlineNotify
            Provider::ptr getProvider(const BaseConnection::ptr &c)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _conns.find(c);
                if (it != _conns.end())
                {
                    return it->second;
                }
                return Provider::ptr();
            }

            // Provider 连接断开：从各 method 的提供者集合中移除，删除 _conns 映射
            void delProvider(const BaseConnection::ptr &c)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _conns.find(c);
                if (it == _conns.end())
                {
                    return;
                }
                for (auto &method : it->second->methods)
                {
                    auto &providers = _providers[method];
                    providers.erase(it->second);
                }
                _conns.erase(it);
            }

            // SERVICE_DISCOVER 响应：查询某 method 当前所有 Provider 的 host 地址
            std::vector<Address> methodHosts(const std::string &method)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _providers.find(method);
                if (it == _providers.end())
                {
                    return std ::vector<Address>();
                }
                std::vector<Address> result;
                for (auto &provider : it->second)
                {
                    result.push_back(provider->host);
                }
                return result;
            }

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, std::set<Provider::ptr>> _providers;
            std::unordered_map<BaseConnection::ptr, Provider::ptr> _conns;
        };

        // -------------------------------------------------------------------------
        // DiscovererManager —— 服务发现者（Discoverer）注册表 + 上下线推送
        //
        // 维护两张映射：
        //   _conns       : BaseConnection → Discoverer
        //   _discoverers : method 名 → set<Discoverer>  （关心该 method 的客户端）
        //
        // 客户端每次 SERVICE_DISCOVER 某 method 时 addDiscoverer，后续该 method 的
        // Provider 上下线会通过 notify() 向这些 Discoverer 推送 ServiceRequest 通知。
        // -------------------------------------------------------------------------
        class DiscovererManager
        {
        public:
            using ptr = std::shared_ptr<DiscovererManager>;

            struct Discoverer
            {
                using ptr = std::shared_ptr<Discoverer>;
                std::mutex _mutex;
                BaseConnection::ptr conn;
                std::vector<std::string> methods; // 该客户端发现过的 method 列表
                Discoverer(const BaseConnection::ptr &c) : conn(c) {}

                void appendMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    methods.push_back(method);
                }
            };

            // SERVICE_DISCOVER 时调用：记录「该连接关心 method」
            Discoverer::ptr addDiscoverer(const BaseConnection::ptr &c, const std::string &method)
            {
                Discoverer::ptr discoverer;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _conns.find(c);
                    if (it != _conns.end())
                    {
                        discoverer = it->second;
                    }
                    else
                    {
                        discoverer = std::make_shared<Discoverer>(c);
                        _conns.insert(std::make_pair(c, discoverer));
                    }
                    auto &discoverers = _discoverers[method];
                    discoverers.insert(discoverer);
                }
                discoverer->appendMethod(method);
                return discoverer;
            }

            // Discoverer 连接断开：从各 method 的发现者集合中移除
            void delDiscoverer(const BaseConnection::ptr &c)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _conns.find(c);
                if (it == _conns.end())
                {
                    return;
                }
                for (auto &method : it->second->methods)
                {
                    auto& discoverers = _discoverers[method];
                    discoverers.erase(it->second);
                }
                _conns.erase(it);
            }

            // Provider 新注册或上线后，通知所有关心该 method 的 Discoverer
            void onlineNotify(const std::string &method, const Address &host)
            {
                return notify(method, host, ServiceOptype::SERVICE_ONLINE);
            }

            // Provider 断连后，通知所有关心该 method 的 Discoverer
            void offlineNotify(const std::string &method, const Address &host)
            {
                return notify(method, host, ServiceOptype::SERVICE_OFFLINE);
            }

        private:
            // 向关心 method 的所有 Discoverer 连接推送 ServiceRequest（非响应，无 rid 匹配）
            void notify(const std::string &method, const Address &host, ServiceOptype optype)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _discoverers.find(method);
                if (it == _discoverers.end())
                {
                    return;
                }
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setHost(host);
                msg_req->setOptype(optype);
                for (auto &discoverer : it->second)
                {
                    discoverer->conn->send(msg_req);
                }
            }

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, std::set<Discoverer::ptr>> _discoverers;
            std::unordered_map<BaseConnection::ptr, Discoverer::ptr> _conns;
        };

        // -------------------------------------------------------------------------
        // PDManager —— Provider + Discoverer 统一管理器（注册中心业务入口）
        //
        // RegistryServer 构造时创建，注册为 Dispatcher 的 REQ_SERVICE Handler。
        //
        // onServiceRequest 分支：
        //   SERVICE_REGISTRY  → addProvider + onlineNotify + registryResponse
        //   SERVICE_DISCOVER  → addDiscoverer + discoverResponse
        //   其他              → errorResponse(RCODE_INVALID_OPTYPE)
        //
        // onConnShutdown（RegistryServer::onConnShutdown 转发）：
        //   若断连方是 Provider → 对每个 method 发 offlineNotify → delProvider
        //   无论何种连接       → delDiscoverer
        // -------------------------------------------------------------------------
        class PDManager
        {
        public:
            using ptr = std::shared_ptr<PDManager>;

            PDManager()
                : _providers(std::make_shared<ProviderManager>()),
                  _discoverers(std::make_shared<DiscovererManager>())
            {
            }

            void onServiceRequest(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                ServiceOptype optype = msg->optype();
                if (optype == ServiceOptype::SERVICE_REGISTRY)
                {
                    ILOG("%s:%d 注册服务 %s", msg->host().first.c_str(), msg->host().second, msg->method().c_str());
                    _providers->addProvider(conn, msg->host(), msg->method());
                    _discoverers->onlineNotify(msg->method(), msg->host());
                    return registryResponse(conn, msg);
                }
                else if (optype == ServiceOptype::SERVICE_DISCOVER)
                {
                    ILOG("客户端要进行 %s 服务发现！", msg->method().c_str());
                    _discoverers->addDiscoverer(conn, msg->method());
                    return discoverResponse(conn, msg);
                }
                else
                {
                    ELOG("收到服务操作请求, 但是操作类型错误！");
                    return errorResponse(conn, msg);
                }
            }

            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                auto provider = _providers->getProvider(conn);
                if (provider.get() != nullptr)
                {
                    ILOG("%s:%d 服务下线", provider->host.first.c_str(), provider->host.second);
                    for (auto &method : provider->methods)
                    {
                        _discoverers->offlineNotify(method, provider->host);
                    }
                    _providers->delProvider(conn);
                }
                _discoverers->delDiscoverer(conn);
            }

        private:
            void errorResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setRCode(RCode::RCODE_INVALID_OPTYPE);
                msg_rsp->setOptype(ServiceOptype::SERVICE_UNKONW);
                conn->send(msg_rsp);
            }

            // 注册成功响应：仅 rcode + optype
            void registryResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setRCode(RCode::RCODE_OK);
                msg_rsp->setOptype(ServiceOptype::SERVICE_REGISTRY);
                conn->send(msg_rsp);
            }

            // 发现响应：返回当前 method 对应的所有 Provider 地址（空列表也表示发现成功）
            void discoverResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setOptype(ServiceOptype::SERVICE_DISCOVER);
                std::vector<Address> hosts = _providers->methodHosts(msg->method());
                msg_rsp->setRCode(RCode::RCODE_OK);
                msg_rsp->setMethod(msg->method());
                msg_rsp->setHost(hosts);
                return conn->send(msg_rsp);
            }

        private:
            ProviderManager::ptr _providers;
            DiscovererManager::ptr _discoverers;
        };
    }
}
