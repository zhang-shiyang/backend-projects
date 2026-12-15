#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "rpc/client/call_manager.hpp"
#include "rpc/client/rpc_invoker.hpp"
#include "rpc/client/service_discovery.hpp"
#include "rpc/client/topic_subscriber.hpp"
#include "rpc/protocol/dispatcher.hpp"
#include "rpc/transport/muduo_transport.hpp"

namespace rpc
{
    namespace client
    {
        class RegistryClient
        {
        public:
            using ptr = std::shared_ptr<RegistryClient>;

            RegistryClient(const std::string &ip, int port)
                : _call_manager(std::make_shared<CallManager>()),
                  _registrar(std::make_shared<ServiceRegistrar>(_call_manager)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&CallManager::onResponse, _call_manager.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

            bool registerMethod(const std::string &method, const Address &host)
            {
                return _registrar->registerMethod(_client->connection(), method, host);
            }

        private:
            CallManager::ptr _call_manager;
            ServiceRegistrar::ptr _registrar;
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _client;
        };

        class DiscoveryClient
        {
        public:
            using ptr = std::shared_ptr<DiscoveryClient>;

            DiscoveryClient(const std::string &ip, int port, const ServiceDiscovery::OfflineCallback &cb)
                : _call_manager(std::make_shared<CallManager>()),
                  _discovery(std::make_shared<ServiceDiscovery>(_call_manager, cb)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&CallManager::onResponse, _call_manager.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_SERVICE, rsp_cb);

                auto req_cb = std::bind(&ServiceDiscovery::onServiceNotification, _discovery.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<ServiceRequest>(MType::REQ_SERVICE, req_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                _client = ClientFactory::create(ip, port);
                _client->setMessageCallback(message_cb);
                _client->connect();
            }

            bool discover(const std::string &method, Address &host)
            {
                return _discovery->discover(_client->connection(), method, host);
            }

        private:
            CallManager::ptr _call_manager;
            ServiceDiscovery::ptr _discovery;
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _client;
        };

        class RpcClient
        {
        public:
            using ptr = std::shared_ptr<RpcClient>;

            RpcClient(bool enable_discovery, const std::string &ip, int port)
                : _enable_discovery(enable_discovery),
                  _call_manager(std::make_shared<CallManager>()),
                  _invoker(std::make_shared<RpcInvoker>(_call_manager)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&CallManager::onResponse, _call_manager.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_RPC, rsp_cb);

                if (_enable_discovery)
                {
                    auto offline_cb = std::bind(&RpcClient::delClient, this, std::placeholders::_1);
                    _discovery_client = std::make_shared<DiscoveryClient>(ip, port, offline_cb);
                }
                else
                {
                    auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                                std::placeholders::_1, std::placeholders::_2);
                    _direct_client = ClientFactory::create(ip, port);
                    _direct_client->setMessageCallback(message_cb);
                    _direct_client->connect();
                }
            }

            bool call(const std::string &method, const Json::Value &params, Json::Value &result)
            {
                BaseClient::ptr client = getClient(method);
                if (!client)
                {
                    return false;
                }
                return _invoker->call(client->connection(), method, params, result);
            }

            bool call(const std::string &method, const Json::Value &params, RpcInvoker::JsonAsyncResponse &result)
            {
                BaseClient::ptr client = getClient(method);
                if (!client)
                {
                    return false;
                }
                return _invoker->call(client->connection(), method, params, result);
            }

            bool call(const std::string &method, const Json::Value &params, const RpcInvoker::JsonResponseCallback &cb)
            {
                BaseClient::ptr client = getClient(method);
                if (!client)
                {
                    return false;
                }
                return _invoker->call(client->connection(), method, params, cb);
            }

        private:
            BaseClient::ptr newClient(const Address &host)
            {
                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                auto client = ClientFactory::create(host.first, host.second);
                client->setMessageCallback(message_cb);
                client->connect();
                putClient(host, client);
                return client;
            }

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

            BaseClient::ptr getClient(const std::string &method)
            {
                if (_enable_discovery)
                {
                    Address host;
                    if (!_discovery_client->discover(method, host))
                    {
                        ELOG("No provider found for method: %s", method.c_str());
                        return BaseClient::ptr();
                    }
                    BaseClient::ptr client = getClient(host);
                    if (!client)
                    {
                        client = newClient(host);
                    }
                    return client;
                }
                return _direct_client;
            }

            void putClient(const Address &host, const BaseClient::ptr &client)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients[host] = client;
            }

            void delClient(const Address &host)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _rpc_clients.erase(host);
            }

        private:
            struct AddressHash
            {
                size_t operator()(const Address &host) const
                {
                    return std::hash<std::string>{}(host.first + ":" + std::to_string(host.second));
                }
            };

            bool _enable_discovery;
            DiscoveryClient::ptr _discovery_client;
            CallManager::ptr _call_manager;
            RpcInvoker::ptr _invoker;
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _direct_client;
            std::mutex _mutex;
            std::unordered_map<Address, BaseClient::ptr, AddressHash> _rpc_clients;
        };

        class TopicClient
        {
        public:
            using ptr = std::shared_ptr<TopicClient>;

            TopicClient(const std::string &ip, int port)
                : _call_manager(std::make_shared<CallManager>()),
                  _subscriber(std::make_shared<TopicSubscriber>(_call_manager)),
                  _dispatcher(std::make_shared<Dispatcher>())
            {
                auto rsp_cb = std::bind(&CallManager::onResponse, _call_manager.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<BaseMessage>(MType::RSP_TOPIC, rsp_cb);

                auto msg_cb = std::bind(&TopicSubscriber::onPublish, _subscriber.get(),
                                        std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType::REQ_TOPIC, msg_cb);

                auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(),
                                            std::placeholders::_1, std::placeholders::_2);
                _broker_client = ClientFactory::create(ip, port);
                _broker_client->setMessageCallback(message_cb);
                _broker_client->connect();
            }

            bool create(const std::string &key)
            {
                return _subscriber->create(_broker_client->connection(), key);
            }

            bool remove(const std::string &key)
            {
                return _subscriber->remove(_broker_client->connection(), key);
            }

            bool subscribe(const std::string &key, const TopicSubscriber::SubCallback &cb)
            {
                return _subscriber->subscribe(_broker_client->connection(), key, cb);
            }

            bool cancel(const std::string &key)
            {
                return _subscriber->cancel(_broker_client->connection(), key);
            }

            bool publish(const std::string &key, const std::string &msg)
            {
                return _subscriber->publish(_broker_client->connection(), key, msg);
            }

            void shutdown()
            {
                _broker_client->shutdown();
            }

        private:
            CallManager::ptr _call_manager;
            TopicSubscriber::ptr _subscriber;
            Dispatcher::ptr _dispatcher;
            BaseClient::ptr _broker_client;
        };
    } // namespace client
} // namespace rpc
