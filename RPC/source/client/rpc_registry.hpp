#pragma once
#include "requestor.hpp"
#include <unordered_set>

namespace rpc
{
    namespace client
    {
        // =========================================================================
        // client/rpc_registry.hpp —— 服务注册发现客户端（test2 客户端侧）
        //
        // 【在框架中的位置】
        //
        //   server/rpc_registry.hpp  → 注册中心：PDManager / ProviderManager
        //   client/rpc_registry.hpp  → 本文件：Provider / Discoverer / MethodHost
        //   client/rpc_client.hpp  → RegistryClient / DiscoveryClient / RpcClient 组装
        //
        // 【本文件三个类】
        //
        //   Provider    → RpcServer 向注册中心注册 method + host（SERVICE_REGISTRY）
        //   MethodHost  → 某 method 的 Provider 地址列表 + 轮询选择
        //   Discoverer  → 服务发现 + 接收上下线推送 + 本地缓存 Provider 地址
        //
        // 【test2 客户端流程】
        //
        //   RpcServer 侧：
        //     RegistryClient → Provider::registryMethod → 注册中心
        //
        //   RpcClient 侧（enableDiscovery=true）：
        //     DiscoveryClient → Discoverer::serviceDiscovery → 拿到 Provider 地址
        //     → RpcClient 连接 Provider 发 RPC
        //     注册中心推送 SERVICE_ONLINE/OFFLINE → Discoverer::onServiceRequest
        //
        // 【与 server 端对应关系】
        //
        //   客户端类          服务端类              消息 optype
        //   ─────────────────────────────────────────────────────
        //   Provider          ProviderManager       SERVICE_REGISTRY
        //   Discoverer        DiscovererManager     SERVICE_DISCOVER / ONLINE / OFFLINE
        // =========================================================================

        // -------------------------------------------------------------------------
        // Provider —— 服务提供者注册客户端
        //
        // 由 RegistryClient 持有，RpcServer 构造 RegistryClient 后调用 registryMethod。
        // 向注册中心发送 SERVICE_REGISTRY，携带 method 与对外 RPC 地址 host。
        // -------------------------------------------------------------------------
        class Provider
        {
        public:
            using ptr = std::shared_ptr<Provider>;
            Provider(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 向注册中心注册一个 RPC 方法及其 Provider 地址
            bool registryMethod(const BaseConnection::ptr &conn, const std::string &method, const Address &host)
            {
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setHost(host);
                msg_req->setOptype(ServiceOptype::SERVICE_REGISTRY);
                BaseMessage::ptr msg_rsp;
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    ELOG("%s 服务注册失败！", method.c_str());
                    return false;
                }
                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(msg_rsp);
                if (service_rsp.get() == nullptr)
                {
                    ELOG("响应类型向下转换失败！");
                    return false;
                }
                if (service_rsp->rcode() != RCode::RCODE_OK)
                {
                    ELOG("服务注册失败, 原因: %s", errReason(service_rsp->rcode()).c_str());
                    return false;
                }
                return true;
            }

        private:
            Requestor::ptr _requestor; // 同步发送注册请求并等待 ServiceResponse
        };

        // -------------------------------------------------------------------------
        // MethodHost —— 单个 method 的 Provider 地址池
        //
        // 支持多个 Provider 提供同一 method 时轮询负载均衡（chooseHost）。
        // Discoverer 在发现成功或收到 ONLINE 通知后维护此对象。
        // -------------------------------------------------------------------------
        class MethodHost
        {
        public:
            using ptr = std::shared_ptr<MethodHost>;
            MethodHost() : _idx(0) {}

            MethodHost(const std::vector<Address> &hosts)
                : _hosts(hosts.begin(), hosts.end()),
                  _idx(0) {}

            // 注册中心推送 SERVICE_ONLINE 时追加 Provider 地址
            void appendHost(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _hosts.push_back(host);
            }

            // 注册中心推送 SERVICE_OFFLINE 时移除 Provider 地址
            void removeHost(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                for (auto it = _hosts.begin(); it != _hosts.end(); ++it)
                {
                    if (*it == host)
                    {
                        _hosts.erase(it);
                        break;
                    }
                }
            }

            // 轮询选取一个 Provider 地址（_idx 递增取模）
            Address chooseHost()
            {
                std::unique_lock<std::mutex> lock(_mutex);
                size_t pos = _idx++ % _hosts.size();
                return _hosts[pos];
            }

            bool empty()
            {
                std::unique_lock<std::mutex> lock(_mutex);
                return _hosts.empty();
            }

        private:
            std::mutex _mutex;           // 保护 _hosts / _idx
            size_t _idx;                 // 轮询下标，chooseHost 每次递增
            std::vector<Address> _hosts; // 该 method 当前可用的 Provider 地址列表
        };

        // -------------------------------------------------------------------------
        // Discoverer —— 服务发现客户端
        //
        // 由 DiscoveryClient 持有，负责：
        //   1. serviceDiscovery —— 向注册中心查询 Provider 列表并缓存
        //   2. onServiceRequest —— 接收注册中心推送的 ONLINE/OFFLINE 通知
        //
        // Dispatcher 注册（DiscoveryClient）：
        //   RSP_SERVICE  → Requestor::onResponse（发现请求的同步响应）
        //   REQ_SERVICE  → Discoverer::onServiceRequest（上下线推送）
        // -------------------------------------------------------------------------
        class Discoverer
        {
        public:
            using OfflineCallback = std ::function<void(const Address &)>;
            using ptr = std::shared_ptr<Discoverer>;

            Discoverer(const Requestor::ptr &requestor, const OfflineCallback &cb)
                : _requestor(requestor),
                  _offline_callback(cb)
            {
            }

            // 发现指定 method 的 Provider 地址；有缓存则直接轮询返回，否则向注册中心查询
            bool serviceDiscovery(const BaseConnection::ptr &conn, const std::string &method, Address &host)
            {
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _method_hosts.find(method);
                    if (it != _method_hosts.end())
                    {
                        if (it->second->empty() == false)
                        {
                            host = it->second->chooseHost();
                            return true;
                        }
                    }
                }
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setOptype(ServiceOptype::SERVICE_DISCOVER);
                BaseMessage::ptr msg_rsp;
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    ELOG("服务发现失败！");
                    return false;
                }
                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(msg_rsp);
                if (!service_rsp)
                {
                    ELOG("服务发现失败！响应类型转换失败！");
                    return false;
                }
                // 能走到这里，代表当前是没有对应的服务提供主机的
                std::unique_lock<std::mutex> lock(_mutex);
                auto method_host = std::make_shared<MethodHost>(service_rsp->hosts());
                if (method_host->empty())
                {
                    ELOG("%s 服务发现失败！没有能够提供服务的主机！", method.c_str());
                    return false;
                }
                host = method_host->chooseHost();
                _method_hosts[method] = method_host;
                return true;
            }

            // 注册中心推送 SERVICE_ONLINE / SERVICE_OFFLINE 时的处理（非响应，不走 Requestor）
            void onServiceRequest(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto optype = msg->optype();
                std::string method = msg->method();
                std::unique_lock<std::mutex> lock(_mutex);
                if (optype == ServiceOptype::SERVICE_ONLINE)
                {
                    auto it = _method_hosts.find(method);
                    if (it == _method_hosts.end())
                    {
                        auto method_host = std::make_shared<MethodHost>();
                        method_host->appendHost(msg->host());
                        _method_hosts[method] = method_host;
                    }
                    else
                    {
                        it->second->appendHost(msg->host());
                    }
                }
                else if (optype == ServiceOptype::SERVICE_OFFLINE)
                {
                    auto it = _method_hosts.find(method);
                    if (it == _method_hosts.end())
                    {
                        return;
                    }
                    it->second->removeHost(msg->host());
                    _offline_callback(msg->host());
                }
            }

        private:
            OfflineCallback _offline_callback;                              // Provider 下线时通知上层（RpcClient::delClient）
            std::mutex _mutex;                                              // 保护 _method_hosts
            std::unordered_map<std::string, MethodHost::ptr> _method_hosts; // method → 地址池缓存
            Requestor::ptr _requestor;                                      // 发送 SERVICE_DISCOVER 并同步等待响应
        };
    }
}