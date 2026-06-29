#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <set>

namespace rpc
{
    namespace server
    {
        // -------------------------------------------------------------------------
        // ProviderManager —— 服务提供者（Provider）注册表
        //
        // 维护两张映射：
        //   _conns     : BaseConnection → Provider   （哪条连接对应一个服务提供者）
        //   _providers : method 名 → set<Provider>  （某个方法有哪些提供者实例）
        //
        // Provider 结构：
        //   conn：与注册中心的长连接
        //   host：该服务对外提供RPC调用的IP+端口地址
        //   methods：当前该提供者已经注册的全部方法名列表
        // 同一连接可以多次注册不同方法，每次注册都会触发注册表更新
        // -------------------------------------------------------------------------
        class ProviderManager
        {
        public:
            using ptr = std::shared_ptr<ProviderManager>;

            // 单个服务提供者信息结构体
            struct Provider
            {
                using ptr = std::shared_ptr<Provider>;
                std::mutex _mutex;                // 成员methods读写互斥锁
                BaseConnection::ptr conn;         // 指向注册中心的长连接
                Address host;                     // 对外RPC服务地址 <ip, port>
                std::vector<std::string> methods; // 当前已注册的所有方法名

                // 构造绑定连接与服务地址
                Provider(const BaseConnection::ptr &c, const Address &h) : conn(c), host(h) {}

                // 线程安全追加注册方法名
                void appendMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    methods.emplace_back(method);
                }
            };

            // 处理服务注册请求：新增/复用Provider，并关联对应方法
            // :c 提供者与注册中心的连接  h 提供者对外服务地址  method 待注册方法名
            void addProvider(const BaseConnection::ptr &c, const Address &h, const std::string &method)
            {
                Provider::ptr provider;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    // 查找当前连接是否已有对应的Provider
                    auto it = _conns.find(c);
                    if (it != _conns.end())
                    {
                        provider = it->second;
                    }
                    else
                    {
                        // 新建Provider并存入连接映射表
                        provider = std::make_shared<Provider>(c, h);
                        _conns.insert(std::make_pair(c, provider));
                    }
                    // 将当前Provider加入该方法的提供者集合
                    auto &providers = _providers[method];
                    providers.insert(provider);
                }
                // 方法加入当前Provider自身列表
                provider->appendMethod(method);
            }

            // 根据连接查找对应的Provider对象   :c 连接对象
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

            // 连接断开时删除对应Provider，清理所有方法下的提供者引用   :c 断开的连接对象
            void delProvider(const BaseConnection::ptr &c)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _conns.find(c);
                if (it == _conns.end())
                {
                    return;
                }
                // 遍历该提供者所有注册方法，从每个方法集合中移除自身
                for (auto &method : it->second->methods)
                {
                    auto &providers = _providers[method];
                    providers.erase(it->second);
                }
                // 删除连接映射
                _conns.erase(it);
            }

            // 查询指定方法所有可用服务提供者地址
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
            std::mutex _mutex; // 整张注册表读写互斥锁
            // key:方法名, value:该方法所有提供者集合
            std::unordered_map<std::string, std::set<Provider::ptr>> _providers;
            // key:连接对象, value:该连接对应的服务提供者
            std::unordered_map<BaseConnection::ptr, Provider::ptr> _conns;
        };

        // -------------------------------------------------------------------------
        // DiscovererManager —— 服务发现者（Discoverer）注册表 + 服务上下线主动推送
        //
        // 维护两张映射：
        //   _conns       : BaseConnection → Discoverer
        //   _discoverers : method 名 → set<Discoverer>  （关心该方法的全部客户端）
        //
        // 客户端每次发起 SERVICE_DISCOVER 查询某个方法时，都会被记录为该方法的订阅发现者；
        // 后续该方法提供者上下线时，注册中心主动推送上线/下线通知给所有订阅该方法的客户端
        // -------------------------------------------------------------------------
        class DiscovererManager
        {
        public:
            using ptr = std::shared_ptr<DiscovererManager>;

            // 服务发现者结构体，代表一个发起过服务发现的客户端连接
            struct Discoverer
            {
                using ptr = std::shared_ptr<Discoverer>;
                std::mutex _mutex;
                BaseConnection::ptr conn;         // 客户端连接
                std::vector<std::string> methods; // 该客户端查询订阅过的所有方法

                // 构造绑定客户端连接
                Discoverer(const BaseConnection::ptr &c) : conn(c) {}

                // 线程安全追加订阅方法
                void appendMethod(const std::string &method)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    methods.push_back(method);
                }
            };

            // 记录客户端订阅某个方法，新增/复用Discoverer对象  :c 客户端连接  method 订阅的方法名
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
                    // 将该发现者加入该方法的订阅集合
                    auto &discoverers = _discoverers[method];
                    discoverers.insert(discoverer);
                }
                discoverer->appendMethod(method);
                return discoverer;
            }

            // 客户端连接断开，清理该发现者在所有方法中的订阅记录  c 断开的客户端连接
            void delDiscoverer(const BaseConnection::ptr &c)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _conns.find(c);
                if (it == _conns.end())
                {
                    return;
                }
                // 遍历所有订阅方法，移除自身订阅
                for (auto &method : it->second->methods)
                {
                    auto &discoverers = _discoverers[method];
                    discoverers.erase(it->second);
                }
                _conns.erase(it);
            }

            // 服务提供者上线通知，推送给所有订阅该方法的客户端   :method 上线服务对应的方法名  host 上线服务地址
            void onlineNotify(const std::string &method, const Address &host)
            {
                return notify(method, host, ServiceOptype::SERVICE_ONLINE);
            }

            // 服务提供者下线通知，推送给所有订阅该方法的客户端   :method 下线服务对应的方法名  host 下线服务地址
            void offlineNotify(const std::string &method, const Address &host)
            {
                return notify(method, host, ServiceOptype::SERVICE_OFFLINE);
            }

        private:
            // 内部通用推送函数：构造上下线通知报文并批量发送给订阅客户端
            // :method 目标方法名  host 服务节点地址  optype 上线/下线操作类型
            void notify(const std::string &method, const Address &host, ServiceOptype optype)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _discoverers.find(method);
                if (it == _discoverers.end())
                {
                    return;
                }
                // 构造主动推送的服务通知请求报文
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setHost(host);
                msg_req->setOptype(optype);
                // 遍历所有订阅者逐个发送
                for (auto &discoverer : it->second)
                {
                    discoverer->conn->send(msg_req);
                }
            }

        private:
            std::mutex _mutex; // 订阅表全局互斥锁
            // key:方法名, value:订阅该方法的所有客户端集合
            std::unordered_map<std::string, std::set<Discoverer::ptr>> _discoverers;
            // key:客户端连接, value:对应发现者对象
            std::unordered_map<BaseConnection::ptr, Discoverer::ptr> _conns;
        };

        // PDManager —— Provider + Discoverer 统一管理器（注册中心核心业务入口）
        // onServiceRequest 分支逻辑：
        //   SERVICE_REGISTRY  → 注册服务 + 推送上线通知 + 回复注册响应
        //   SERVICE_DISCOVER  → 记录订阅关系 + 查询并返回所有服务地址
        //   非法操作类型      → 返回错误响应
        //
        // onConnShutdown 连接断开处理：
        //   若断开方是服务提供者 → 逐个推送下线通知给对应订阅者 + 注销Provider
        //   无论何种连接       → 清理该客户端的所有订阅记录
        class PDManager
        {
        public:
            using ptr = std::shared_ptr<PDManager>;

            PDManager()
                : _providers(std::make_shared<ProviderManager>()),
                  _discoverers(std::make_shared<DiscovererManager>())
            {
            }

            // 处理客户端发来的服务注册/发现请求
            // : conn 对应客户端连接  msg 解析完成的服务请求报文
            void onServiceRequest(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                ServiceOptype optype = msg->optype();
                if (optype == ServiceOptype::SERVICE_REGISTRY)
                {
                    ILOG("%s:%d 注册服务 %s", msg->host().first.c_str(), msg->host().second, msg->method().c_str());
                    // 注册服务提供者
                    _providers->addProvider(conn, msg->host(), msg->method());
                    // 推送上线通知给该方法所有订阅客户端
                    _discoverers->onlineNotify(msg->method(), msg->host());
                    // 回复注册成功响应
                    return registryResponse(conn, msg);
                }
                else if (optype == ServiceOptype::SERVICE_DISCOVER)
                {
                    ILOG("客户端要进行 %s 服务发现！", msg->method().c_str());
                    // 记录客户端对该方法的订阅关系
                    _discoverers->addDiscoverer(conn, msg->method());
                    // 查询并返回所有服务节点
                    return discoverResponse(conn, msg);
                }
                else
                {
                    ELOG("收到服务操作请求, 但是操作类型错误！");
                    return errorResponse(conn, msg);
                }
            }

            // 连接断开统一处理入口  : conn 断开的连接对象
            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                // 判断是否为服务提供者，若为提供者则触发下线通知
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
                // 清理该连接对应的所有订阅信息
                _discoverers->delDiscoverer(conn);
            }

        private:
            // 构造并回复操作类型非法错误响应  :conn 客户端连接  msg 原始请求报文
            void errorResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setRCode(RCode::RCODE_INVALID_OPTYPE);
                msg_rsp->setOptype(ServiceOptype::SERVICE_UNKONW);
                conn->send(msg_rsp);
            }

            // 回复服务注册成功响应    :conn 提供者连接   msg 原始注册请求
            void registryResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setRCode(RCode::RCODE_OK);
                msg_rsp->setOptype(ServiceOptype::SERVICE_REGISTRY);
                conn->send(msg_rsp);
            }

            //  处理服务发现：查询所有节点并组装地址列表回复客户端   :conn 发起发现的客户端连接  msg 原始发现请求
            void discoverResponse(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<ServiceResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_SERVICE);
                msg_rsp->setOptype(ServiceOptype::SERVICE_DISCOVER);
                // 查询该方法全部服务地址
                std::vector<Address> hosts = _providers->methodHosts(msg->method());
                msg_rsp->setRCode(RCode::RCODE_OK);
                msg_rsp->setMethod(msg->method());
                msg_rsp->setHost(hosts);
                return conn->send(msg_rsp);
            }

        private:
            ProviderManager::ptr _providers;     // 服务提供者管理器
            DiscovererManager::ptr _discoverers; // 服务订阅/发现者管理器
        };
    }
}
