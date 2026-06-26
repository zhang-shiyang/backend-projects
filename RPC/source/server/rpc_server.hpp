#include "../common/dispatcher.hpp"
#include "../client/rpc_client.hpp"
#include "rpc_router.hpp"
#include "rpc_registry.hpp"
#include "rpc_topic.hpp"

// =========================================================================
        // rpc_server.hpp —— 服务端门面层（三种 Server 的组装与启动）
        //
        // 【在框架中的位置】
        //
        //   本文件不实现具体业务，只负责「拼装」各模块并对外提供简洁 API：
        //
        //     ServerFactory（net.hpp）     → TCP 监听与 IO
        //     Dispatcher（dispatcher.hpp） → 按 MType 路由
        //     业务模块                      → RpcRouter / PDManager / TopicManager
        //     rpc_server.hpp               → 本文件：三者组合为可运行的 Server
        //
        // 【三个 Server 与测试用例】
        //
        //   类              端口示例    测试        处理的 MType
        //   ─────────────────────────────────────────────────────────────
        //   RpcServer       9090       test1/test2  REQ_RPC
        //   RegistryServer  8080       test2        REQ_SERVICE
        //   TopicServer     7070       test3        REQ_TOPIC
        //
        // 【统一的构造模式】
        //
        //   1. 创建业务 Manager/Router + Dispatcher
        //   2. dispatcher->registerHandler<T>(mtype, 业务回调)
        //   3. ServerFactory::create(port)
        //   4. server->setMessageCallback(bind Dispatcher::onMessage)
        //   5. （可选）server->setCloseCallback(断连清理)
        //   6. start() → 阻塞运行事件循环
        //
        // 【依赖说明】
        //   RpcServer 启用注册中心时会 #include 并实例化 client::RegistryClient，
        //   即服务端作为「客户端」连向 RegistryServer 完成 Provider 注册。
        // =========================================================================

namespace rpc
{
    namespace server
    {
        // -------------------------------------------------------------------------
        // RegistryServer —— 服务注册中心（test2）
        //
        // 组合：PDManager + Dispatcher + BaseServer
        //
        // 职责：接收 Provider 的 SERVICE_REGISTRY、Discoverer 的 SERVICE_DISCOVER，
        //       并在 Provider 上下线时推送通知。
        //
        // 用法（registry_server.cpp）：
        //   RegistryServer reg_server(8080);
        //   reg_server.start();
        // -------------------------------------------------------------------------
        class RegistryServer
        {
        public:
            using ptr = std::shared_ptr<RegistryServer>;

            RegistryServer(int port)
                : _pd_manager(std::make_shared<PDManager>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                auto service_cb = std::bind(&PDManager::onServiceRequest, _pd_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<ServiceRequest>(MType::REQ_SERVICE, service_cb);

                _server = rpc::ServerFactory::create(port);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);

                // Provider/Discoverer 断连时清理注册表并触发下线通知
                auto close_cb = std::bind(&RegistryServer::onConnShutdown, this, std::placeholders::_1);
                _server->setCloseCallback(close_cb);
            }

            void start()
            {
                _server->start();
            }

        private:
            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                _pd_manager->onConnShutdown(conn);
            }

        private:
            PDManager::ptr _pd_manager;
            Dispatcher::ptr _dispatcher;
            BaseServer::ptr _server;
        };


        // -------------------------------------------------------------------------
        // RpcServer —— RPC 服务提供者（test1 直连 / test2 带注册中心）
        //
        // 组合：RpcRouter + Dispatcher + BaseServer [+ RegistryClient]
        //
        // 两套地址（云部署时尤其重要）：
        //   access_addr          —— 对外公布的 RPC 地址 <ip, port>（注册到注册中心、客户端实际连接）
        //   registry_server_addr —— 注册中心地址（enableRegistry=true 时使用）
        //
        // registerMethod 流程：
        //   1. 若启用注册 → RegistryClient 向注册中心发 SERVICE_REGISTRY
        //   2. RpcRouter::registerMethod → ServiceManager 本地注册回调
        //
        // 用法：
        //   test1: RpcServer server(Address("127.0.0.1", 9090));
        //   test2: RpcServer server(addr, true, Address("127.0.0.1", 8080));
        // -------------------------------------------------------------------------
        class RpcServer
        {
        public:
            using ptr = std::shared_ptr<RpcServer>;

            RpcServer(const Address &access_addr, bool enableRegistry = false, const Address &registry_server_addr = Address())
                : _enableRegistry(enableRegistry),
                  _access_addr(access_addr),
                  _router(std::make_shared<rpc::server::RpcRouter>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                if (enableRegistry)
                {
                    _reg_client = std::make_shared<client::RegistryClient>(
                        registry_server_addr.first, registry_server_addr.second);
                }
                
                auto rpc_cb = std::bind(&RpcRouter::onRpcRequest, _router.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<rpc::RpcRequest>(rpc::MType::REQ_RPC, rpc_cb);

                _server = rpc::ServerFactory::create(access_addr.second);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);
            }

            void registerMethod(const ServiceDescribe::ptr &service)
            {
                if (_enableRegistry)
                {
                    _reg_client->registryMethod(service->method(), _access_addr);
                }
                _router->registerMethod(service);
            }

            void start()
            {
                _server->start();
            }

        private:
            bool _enableRegistry;
            Address _access_addr;
            client::RegistryClient::ptr _reg_client;
            RpcRouter::ptr _router;
            Dispatcher::ptr _dispatcher;
            BaseServer::ptr _server;
        };

        // -------------------------------------------------------------------------
        // TopicServer —— 主题发布/订阅服务（test3）
        //
        // 组合：TopicManager + Dispatcher + BaseServer
        //
        // 职责：处理 create/subscribe/publish 等主题操作；
        //       订阅者断连时通过 onConnShutdown → TopicManager::onShutdown 清理。
        //
        // 用法（test3/server.cpp）：
        //   auto server = std::make_shared<TopicServer>(7070);
        //   server->start();
        // -------------------------------------------------------------------------
        class TopicServer
        {
        public:
            using ptr = std::shared_ptr<TopicServer>;
            
            TopicServer(int port)
                : _topic_manager(std::make_shared<TopicManager>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                auto topic_cb = std::bind(&TopicManager::onTopicRequest, _topic_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType::REQ_TOPIC, topic_cb);

                _server = rpc::ServerFactory::create(port);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);

                auto close_cb = std::bind(&TopicServer::onConnShutdown, this, std::placeholders::_1);
                _server->setCloseCallback(close_cb);
            }

            void start()
            {
                _server->start();
            }

        private:
            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                _topic_manager->onShutdown(conn);
            }

        private:
            TopicManager::ptr _topic_manager;
            Dispatcher::ptr _dispatcher;
            BaseServer::ptr _server;
        };
    }
}