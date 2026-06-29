#include "../common/dispatcher.hpp"
#include "../client/rpc_client.hpp"
#include "rpc_router.hpp"
#include "rpc_registry.hpp"
#include "rpc_topic.hpp"

namespace rpc
{
    namespace server
    {
        // -------------------------------------------------------------------------
        // RegistryServer —— 服务注册中心服务端
        //
        // 内部组合组件：PDManager(提供者&订阅者管理) + Dispatcher(消息分发) + BaseServer(网络服务)
        //
        // 核心职责：
        // 1. 接收服务提供者 SERVICE_REGISTRY 注册请求，记录服务节点并推送上线通知
        // 2. 接收客户端 SERVICE_DISCOVER 服务发现请求，返回对应服务节点列表并建立订阅关系
        // 3. 连接断开时自动触发服务下线、清理订阅关系、推送下线通知给所有订阅客户端
        //
        // 使用示例（registry_server.cpp）：
        //   RegistryServer reg_server(8080);
        //   reg_server.start();
        // -------------------------------------------------------------------------
        class RegistryServer
        {
        public:
            using ptr = std::shared_ptr<RegistryServer>;

            // 构造注册中心，绑定监听端口，完成回调注册与组件初始化   : port 注册中心监听端口
            RegistryServer(int port)
                : _pd_manager(std::make_shared<PDManager>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                // 注册服务类型消息处理器：REQ_SERVICE 请求交由 PDManager 处理
                auto service_cb = std::bind(&PDManager::onServiceRequest, _pd_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<ServiceRequest>(MType::REQ_SERVICE, service_cb);

                // 创建网络服务对象，设置全局消息回调为分发器入口
                _server = rpc::ServerFactory::create(port);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);

                // 注册连接关闭回调，断连交由PDManager做下线清理
                auto close_cb = std::bind(&RegistryServer::onConnShutdown, this, std::placeholders::_1);
                _server->setCloseCallback(close_cb);
            }

            // 启动注册中心，开启端口监听与事件循环（阻塞运行）
            void start()
            {
                _server->start();
            }

        private:
            // 连接断开回调入口，转发至PDManager处理下线逻辑
            // :conn 断开的客户端连接
            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                _pd_manager->onConnShutdown(conn);
            }

        private:
            PDManager::ptr _pd_manager;  // 服务提供者、服务发现订阅者统一管理器
            Dispatcher::ptr _dispatcher; // 消息分发器，按消息类型路由处理函数
            BaseServer::ptr _server;     // 底层网络服务对象
        };

        // -------------------------------------------------------------------------
        // RpcServer —— RPC服务提供者服务端
        //
        // 内部组合组件：RpcRouter(RPC请求路由) + Dispatcher(消息分发) + BaseServer(网络服务)
        // 可选附加：RegistryClient 对接注册中心，实现服务自动注册
        //
        // 双地址设计（云环境部署关键）：
        //   access_addr          对外暴露RPC访问地址，注册到注册中心，供客户端发起调用
        //   registry_server_addr 注册中心地址，开启注册模式时用于连接注册中心上报服务
        //
        // registerMethod 注册流程：
        // 1. 若开启注册模式：RegistryClient 向注册中心发送 SERVICE_REGISTRY 注册报文
        // 2. 本地 RpcRouter 完成方法元数据注册，保存参数、返回值校验规则与业务回调
        //
        // 使用示例：
        //   test1 直连模式：RpcServer server(Address("127.0.0.1", 9090));
        //   test2 带注册中心模式：RpcServer server(addr, true, Address("127.0.0.1", 8080));
        // -------------------------------------------------------------------------
        class RpcServer
        {
        public:
            using ptr = std::shared_ptr<RpcServer>;

            // 构造RPC服务提供者
            // :access_addr 对外RPC服务地址IP+端口
            //  enableRegistry 是否启用注册中心自动注册 registry_server_addr 注册中心地址，启用注册时必填
            RpcServer(const Address &access_addr, bool enableRegistry = false, const Address &registry_server_addr = Address())
                : _enableRegistry(enableRegistry),
                  _access_addr(access_addr),
                  _router(std::make_shared<rpc::server::RpcRouter>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                // 启用注册中心则创建注册客户端
                if (enableRegistry)
                {
                    _reg_client = std::make_shared<client::RegistryClient>(
                        registry_server_addr.first, registry_server_addr.second);
                }

                // 注册RPC请求处理器，REQ_RPC 消息交由RpcRouter路由处理
                auto rpc_cb = std::bind(&RpcRouter::onRpcRequest, _router.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<rpc::RpcRequest>(rpc::MType::REQ_RPC, rpc_cb);

                // 创建网络服务，绑定本机监听端口，设置消息分发回调
                _server = rpc::ServerFactory::create(access_addr.second);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);
            }

            // 注册一个RPC方法，本地保存+可选上报注册中心
            // service 封装好的RPC方法元数据对象
            void registerMethod(const ServiceDescribe::ptr &service)
            {
                if (_enableRegistry)
                {
                    _reg_client->registryMethod(service->method(), _access_addr);
                }
                _router->registerMethod(service);
            }

            // 启动RPC服务，开启监听与事件循环（阻塞运行）
            void start()
            {
                _server->start();
            }

        private:
            bool _enableRegistry;                    // 是否开启注册中心模式
            Address _access_addr;                    // 对外提供RPC调用的服务地址
            client::RegistryClient::ptr _reg_client; // 注册中心客户端，用于上报服务
            RpcRouter::ptr _router;                  // RPC请求路由处理器，处理参数校验、业务调用、应答封装
            Dispatcher::ptr _dispatcher;             // 消息类型分发器
            BaseServer::ptr _server;                 // 底层网络服务
        };

        // -------------------------------------------------------------------------
        // TopicServer —— 发布订阅主题服务端
        //
        // 内部组合组件：TopicManager(订阅主题管理) + Dispatcher(消息分发) + BaseServer(网络服务)
        //
        // 核心职责：
        // 1. 处理主题创建、删除、订阅、取消订阅、消息发布五类操作请求
        // 2. 发布消息时向该主题全部订阅者批量推送报文
        // 3. 订阅客户端断连时自动清理双向订阅关联关系
        //
        // 使用示例（test3/server.cpp）：
        //   auto server = std::make_shared<TopicServer>(7070);
        //   server->start();
        // -------------------------------------------------------------------------
        class TopicServer
        {
        public:
            using ptr = std::shared_ptr<TopicServer>;

            // 构造主题服务，绑定端口，注册消息与断连回调
            // :port 主题服务监听端口
            TopicServer(int port)
                : _topic_manager(std::make_shared<TopicManager>()),
                  _dispatcher(std::make_shared<rpc::Dispatcher>())
            {
                // 注册主题请求处理器，REQ_TOPIC 消息交由TopicManager分发处理
                auto topic_cb = std::bind(&TopicManager::onTopicRequest, _topic_manager.get(), std::placeholders::_1, std::placeholders::_2);
                _dispatcher->registerHandler<TopicRequest>(MType::REQ_TOPIC, topic_cb);

                // 创建网络服务，设置消息分发入口
                _server = rpc::ServerFactory::create(port);
                auto message_cb = std::bind(&rpc::Dispatcher::onMessage, _dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
                _server->setMessageCallback(message_cb);

                // 注册连接关闭回调，断连触发订阅清理逻辑
                auto close_cb = std::bind(&TopicServer::onConnShutdown, this, std::placeholders::_1);
                _server->setCloseCallback(close_cb);
            }

            // 启动主题服务，开启端口监听与事件循环（阻塞运行）
            void start()
            {
                _server->start();
            }

        private:
            // 连接断开回调，转发至TopicManager清理订阅关系
            //: conn 断开的客户端连接
            void onConnShutdown(const BaseConnection::ptr &conn)
            {
                _topic_manager->onShutdown(conn);
            }

        private:
            TopicManager::ptr _topic_manager; // 主题、订阅关系核心管理器
            Dispatcher::ptr _dispatcher;      // 消息分发器，路由主题操作请求
            BaseServer::ptr _server;          // 底层网络服务对象
        };
    }
}