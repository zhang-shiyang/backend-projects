#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "rpc/client/call_manager.hpp"
#include "rpc/common/logger.hpp"
#include "rpc/common/utils.hpp"
#include "rpc/protocol/message.hpp"

namespace rpc
{
    namespace client
    {
        class ServiceRegistrar
        {
        public:
            using ptr = std::shared_ptr<ServiceRegistrar>;

            explicit ServiceRegistrar(const CallManager::ptr &call_manager) : _call_manager(call_manager) {}

            bool registerMethod(const BaseConnection::ptr &conn, const std::string &method, const Address &host)
            {
                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UuidGenerator::next());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setHost(host);
                msg_req->setOptype(ServiceOptype::SERVICE_REGISTRY);

                BaseMessage::ptr msg_rsp;
                if (!_call_manager->send(conn, msg_req, msg_rsp))
                {
                    ELOG("Failed to register method: %s", method.c_str());
                    return false;
                }
                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(msg_rsp);
                if (!service_rsp)
                {
                    ELOG("Failed to cast register response to ServiceResponse!");
                    return false;
                }
                if (service_rsp->rcode() != RCode::RCODE_OK)
                {
                    ELOG("Register method '%s' rejected: %s", method.c_str(), errReason(service_rsp->rcode()).c_str());
                    return false;
                }
                return true;
            }

        private:
            CallManager::ptr _call_manager;
        };

        class HostPool
        {
        public:
            using ptr = std::shared_ptr<HostPool>;

            HostPool() : _idx(0) {}
            explicit HostPool(const std::vector<Address> &hosts) : _idx(0), _hosts(hosts) {}

            void appendHost(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                if (std::find(_hosts.begin(), _hosts.end(), host) == _hosts.end())
                {
                    _hosts.push_back(host);
                }
            }

            void removeHost(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = std::find(_hosts.begin(), _hosts.end(), host);
                if (it != _hosts.end())
                {
                    _hosts.erase(it);
                }
            }

            bool chooseHost(Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                if (_hosts.empty())
                {
                    return false;
                }
                size_t pos = _idx++ % _hosts.size();
                host = _hosts[pos];
                return true;
            }

            bool empty()
            {
                std::unique_lock<std::mutex> lock(_mutex);
                return _hosts.empty();
            }

        private:
            std::mutex _mutex;
            size_t _idx;
            std::vector<Address> _hosts;
        };

        class ServiceDiscovery
        {
        public:
            using ptr = std::shared_ptr<ServiceDiscovery>;
            using OfflineCallback = std::function<void(const Address &)>;

            ServiceDiscovery(const CallManager::ptr &call_manager, const OfflineCallback &cb)
                : _offline_callback(cb), _call_manager(call_manager) {}

            bool discover(const BaseConnection::ptr &conn, const std::string &method, Address &host)
            {
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _method_hosts.find(method);
                    if (it != _method_hosts.end() && it->second->chooseHost(host))
                    {
                        return true;
                    }
                }

                auto msg_req = MessageFactory::create<ServiceRequest>();
                msg_req->setId(UuidGenerator::next());
                msg_req->setMType(MType::REQ_SERVICE);
                msg_req->setMethod(method);
                msg_req->setOptype(ServiceOptype::SERVICE_DISCOVER);

                BaseMessage::ptr msg_rsp;
                if (!_call_manager->send(conn, msg_req, msg_rsp))
                {
                    ELOG("Service discovery request failed for method: %s", method.c_str());
                    return false;
                }
                auto service_rsp = std::dynamic_pointer_cast<ServiceResponse>(msg_rsp);
                if (!service_rsp)
                {
                    ELOG("Failed to cast discovery response to ServiceResponse!");
                    return false;
                }
                if (service_rsp->rcode() != RCode::RCODE_OK)
                {
                    ELOG("Service discovery error: %s", errReason(service_rsp->rcode()).c_str());
                    return false;
                }

                std::unique_lock<std::mutex> lock(_mutex);
                auto pool = std::make_shared<HostPool>(service_rsp->hosts());
                if (!pool->chooseHost(host))
                {
                    ELOG("No available provider hosts for method: %s", method.c_str());
                    return false;
                }
                _method_hosts[method] = pool;
                return true;
            }

            void onServiceNotification(const BaseConnection::ptr &conn, const ServiceRequest::ptr &msg)
            {
                (void)conn;
                auto optype = msg->optype();
                std::string method = msg->method();
                bool trigger_offline = false;

                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    if (optype == ServiceOptype::SERVICE_ONLINE)
                    {
                        auto it = _method_hosts.find(method);
                        if (it == _method_hosts.end())
                        {
                            auto pool = std::make_shared<HostPool>();
                            pool->appendHost(msg->host());
                            _method_hosts[method] = pool;
                        }
                        else
                        {
                            it->second->appendHost(msg->host());
                        }
                    }
                    else if (optype == ServiceOptype::SERVICE_OFFLINE)
                    {
                        auto it = _method_hosts.find(method);
                        if (it != _method_hosts.end())
                        {
                            it->second->removeHost(msg->host());
                            trigger_offline = true;
                        }
                    }
                }

                if (trigger_offline && _offline_callback)
                {
                    _offline_callback(msg->host());
                }
            }

        private:
            OfflineCallback _offline_callback;
            std::mutex _mutex;
            std::unordered_map<std::string, HostPool::ptr> _method_hosts;
            CallManager::ptr _call_manager;
        };
    } // namespace client
} // namespace rpc
