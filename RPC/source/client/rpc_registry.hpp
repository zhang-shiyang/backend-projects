#pragma once
#include "requestor.hpp"
#include <unordered_set>

namespace rpc
{
    namespace client
    {
        // Provider —— 服务注册客户端封装
        // 作用：RPC服务提供者调用该类接口，向注册中心发送服务注册请求，完成方法上报
        class Provider
        {
        public:
            using ptr = std::shared_ptr<Provider>;

            // 构造注册辅助对象，依赖Requestor完成同步收发应答
            // :requestor 请求应答匹配管理器
            Provider(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 向注册中心注册一个RPC方法，上报本机对外服务地址
            // :conn 与注册中心的网络连接  method 待注册RPC方法名
            // :host 当前服务对外提供RPC调用的IP+端口地址
            bool registryMethod(const BaseConnection::ptr &conn, const std::string &method, const Address &host)
            {
                // 组装服务注册请求报文
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setHost(host);
                msg_req->setOptype(ServiceOptype::SERVICE_REGISTRY);

                BaseMessage::ptr msg_rsp;
                // 同步发送请求并阻塞等待应答
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    ELOG("%s 服务注册失败！", method.c_str());
                    return false;
                }

                // 基类消息向下转型为服务应答消息
                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(msg_rsp);
                if (service_rsp.get() == nullptr)
                {
                    ELOG("响应类型向下转换失败！");
                    return false;
                }

                // 校验注册返回状态码
                if (service_rsp->rcode() != RCode::RCODE_OK)
                {
                    ELOG("服务注册失败, 原因: %s", errReason(service_rsp->rcode()).c_str());
                    return false;
                }
                return true;
            }

        private:
            Requestor::ptr _requestor; // 负责同步发送注册请求、匹配接收注册应答
        };

        // MethodHost —— 单个RPC方法的服务节点地址池
        // 功能：缓存同一个方法所有可用Provider节点，内置简单轮询负载均衡策略
        // 触发更新时机：
        // 1. 首次服务发现，批量初始化地址列表
        // 2. 注册中心推送 SERVICE_ONLINE，新增节点
        // 3. 注册中心推送 SERVICE_OFFLINE，剔除下线节点
        class MethodHost
        {
        public:
            using ptr = std::shared_ptr<MethodHost>;

            // 空构造，轮询下标初始化为0
            MethodHost() : _idx(0) {}

            // 批量构造，初始化节点地址列表
            // : hosts 该方法所有可用服务节点地址数组
            MethodHost(const std::vector<Address> &hosts)
                : _hosts(hosts.begin(), hosts.end()),
                  _idx(0) {}

            // 线程安全新增一个服务节点（处理上线推送）
            // :host 新上线服务地址
            void appendHost(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _hosts.push_back(host);
            }

            // 线程安全移除指定服务节点（处理下线推送）
            // :host 下线服务地址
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

            // 轮询策略选择一个可用服务节点
            Address chooseHost()
            {
                std::unique_lock<std::mutex> lock(_mutex);
                size_t pos = _idx++ % _hosts.size();
                return _hosts[pos];
            }

            // 判断当前地址池是否为空，无可用节点
            bool empty()
            {
                std::unique_lock<std::mutex> lock(_mutex);
                return _hosts.empty();
            }

        private:
            std::mutex _mutex;           // 保护地址列表与轮询下标的并发读写
            size_t _idx;                 // 轮询累加下标，实现简单轮询负载均衡
            std::vector<Address> _hosts; // 当前该方法全部可用服务节点地址
        };

        // Discoverer —— 服务发现核心客户端
        // 上层由RegistryClient持有，两大核心能力：
        // 1. serviceDiscovery：主动向注册中心查询方法节点列表，本地缓存MethodHost
        // 2. onServiceRequest：被动接收注册中心上下线推送，实时更新本地地址缓存
        //
        // 消息分发区分两类服务消息：
        // - RSP_SERVICE：主动发现请求的应答，交由Requestor做RID匹配
        // - REQ_SERVICE：服务上下线主动推送消息，直接进入本类回调更新缓存
        class Discoverer
        {
        public:
            using ptr = std::shared_ptr<Discoverer>;
            // 节点下线回调类型：通知上层RegistryClient销毁对应连接
            using OfflineCallback = std ::function<void(const Address &)>;

            // 构造服务发现器
            // :requestor 请求应答管理器，用于发起主动服务发现  cb 节点下线通知回调
            Discoverer(const Requestor::ptr &requestor, const OfflineCallback &cb)
                : _requestor(requestor),
                  _offline_callback(cb)
            {
            }

            // 获取一个可用服务节点：有缓存直接轮询选取，无缓存则主动发起服务发现
            // :conn 注册中心连接   method 需要调用的RPC方法名
            // :host 出参，选中的服务节点地址
            bool serviceDiscovery(const BaseConnection::ptr &conn, const std::string &method, Address &host)
            {
                // 先查本地缓存，存在且非空直接轮询返回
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

                // 缓存不存在或为空，向注册中心发起服务发现请求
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

                // 初始化该方法的地址池缓存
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

            // 处理注册中心主动推送的上下线通知（非应答消息，不走Requestor匹配）
            // :conn 注册中心连接  msg 推送的上线/下线通知报文
            void onServiceRequest(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                auto optype = msg->optype();
                std::string method = msg->method();
                std::unique_lock<std::mutex> lock(_mutex);

                if (optype == ServiceOptype::SERVICE_ONLINE)
                {
                    // 服务上线：新增节点到地址池，无缓存则新建MethodHost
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
                    // 服务下线：从地址池删除节点，触发上层下线回调销毁连接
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
            OfflineCallback _offline_callback;                              // 节点下线回调，通知上层清理连接
            std::mutex _mutex;                                              // 保护方法地址映射表并发修改
            std::unordered_map<std::string, MethodHost::ptr> _method_hosts; // 方法名 -> 对应节点地址池缓存
            Requestor::ptr _requestor;                                      // 用于主动发起服务发现同步请求
        };
    }
}