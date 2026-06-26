// =========================================================================
    // dispatcher.hpp —— 消息路由层（MType → 业务 Handler 的分发器）
    //
    // 【在框架中的位置】
    //
    //   net.hpp         → LVProtocol 解析出 BaseMessage 后，调用 MessageCallback
    //   dispatcher.hpp  → 本文件：按 msg->mtype() 查找 Handler 并转发
    //   业务模块        → RpcRouter / TopicManager / Requestor 等作为 Handler 被注册
    //
    // 【数据流】
    //
    //   MuduoServer/Client::onMessage
    //     → LVProtocol 解析 → BaseMessage::ptr
    //     → MessageCallback（bind 到 Dispatcher::onMessage）
    //     → _handlers[mtype] → CallbackT<T>::onMessage
    //     → dynamic_pointer_cast<T> → 用户注册的 std::function
    //
    // 【设计模式】
    //
    //   · 类型擦除：Callback 基类 + CallbackT<T> 模板子类，路由表统一存 Callback::ptr
    //   · 注册表：unordered_map<MType, Callback::ptr>，启动时 registerHandler 填充
    //   · 一个 MType 对应一个 Handler（后注册会覆盖先注册）
    //
    // 【各模块注册示例】
    //
    //   模块              注册 mtype              Handler 类型        处理函数
    //   ─────────────────────────────────────────────────────────────────────────
    //   RpcServer         REQ_RPC                 RpcRequest          RpcRouter::onRpcRequest
    //   TopicServer       REQ_TOPIC               TopicRequest        TopicManager::onTopicRequest
    //   RegistryServer    REQ_SERVICE             ServiceRequest      PDManager::onServiceRequest
    //   RpcClient         RSP_RPC                 BaseMessage         Requestor::onResponse
    //   RegistryClient    RSP_SERVICE             BaseMessage         Requestor::onResponse
    //   DiscoveryClient   RSP_SERVICE             BaseMessage         Requestor::onResponse
    //                     REQ_SERVICE             ServiceRequest      Discoverer::onServiceRequest
    //   TopicClient       RSP_TOPIC               BaseMessage         Requestor::onResponse
    //                     REQ_TOPIC               TopicRequest        TopicManager 推送回调
    //
    // 【典型装配代码】（以 RpcServer 为例）
    //
    //   _dispatcher = std::make_shared<Dispatcher>();
    //   _dispatcher->registerHandler<RpcRequest>(MType::REQ_RPC, rpc_cb);
    //   auto message_cb = std::bind(&Dispatcher::onMessage, _dispatcher.get(), _1, _2);
    //   _server->setMessageCallback(message_cb);
    // =========================================================================

    // -------------------------------------------------------------------------
    // Callback —— 类型擦除的回调基类
    //
    // 路由表 _handlers 存储 Callback::ptr，不暴露具体消息类型 T。
    // 子类 CallbackT<T> 负责 dynamic_pointer_cast 并调用用户 handler。
    // -------------------------------------------------------------------------

#pragma once
#include "net.hpp"
#include "message.hpp"

namespace rpc
{   
    // -------------------------------------------------------------------------
    // Callback —— 类型擦除的回调基类
    //
    // 路由表 _handlers 存储 Callback::ptr，不暴露具体消息类型 T。
    // 子类 CallbackT<T> 负责 dynamic_pointer_cast 并调用用户 handler。
    // -------------------------------------------------------------------------
    class Callback
    {
    public:
        using ptr = std::shared_ptr<Callback>;
        virtual void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) = 0;
    };

    // -------------------------------------------------------------------------
    // CallbackT<T> —— 带类型的回调包装器
    //
    // 将用户注册的 std::function<void(conn, shared_ptr<T>&)> 包装为 Callback 接口。
    // onMessage 内部用 dynamic_pointer_cast<T> 将 BaseMessage 向下转型，
    // 使 Handler 直接拿到 RpcRequest / TopicRequest 等具体类型，无需手动 cast。
    //
    // 模板参数 T 的选择：
    //   · 服务端处理请求 → 注册具体请求类型（RpcRequest、TopicRequest …）
    //   · 客户端收响应   → 常注册 BaseMessage（Requestor 只需 rid，不关心具体子类）
    //   · 客户端收推送   → 注册 TopicRequest（服务端 pushMessage 用此类型推送）
    // -------------------------------------------------------------------------
    template <class T>
    class CallbackT : public Callback
    {
    public:
        using ptr = std::shared_ptr<CallbackT<T>>;
        using MessageCallback = std::function<void(const BaseConnection::ptr &conn, std::shared_ptr<T> &msg)>;
        CallbackT(const MessageCallback &handler) : _handler(handler) {}

        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) override
        {
            auto type_msg = std::dynamic_pointer_cast<T>(msg);
            _handler(conn, type_msg);
        }
    private:
        MessageCallback _handler;
    };


    // -------------------------------------------------------------------------
    // Dispatcher —— 消息分发器
    //
    // 每个 Server / Client 实例通常持有一个 Dispatcher::ptr，
    // 在构造时 registerHandler 注册本模块关心的 mtype，再将 onMessage 绑定到网络回调。
    // -------------------------------------------------------------------------
    class Dispatcher
    {
    public:
        using ptr = std::shared_ptr<Dispatcher>;

        // 注册 mtype → handler 映射；线程安全（加锁写入 _handlers）
        template <typename T>
        void registerHandler(MType mtype, const typename CallbackT<T>::MessageCallback &handler)
        {
            std::unique_lock<std::mutex> lock(_mutex);
            auto cb = std::make_shared<CallbackT<T>>(handler);
            _handlers.insert(std::make_pair(mtype, cb));
        }

        // 网络层 MessageCallback 的统一入口：按 mtype 查表分发
        // 找不到 Handler 时 ELOG 并 shutdown 连接（协议双方应约定好 mtype，不应出现）
        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg)
        {
            std::unique_lock<std::mutex> lock(_mutex);
            auto it = _handlers.find(msg->mtype());
            if (it != _handlers.end())
            {
                return it->second->onMessage(conn, msg);
            }
            ELOG("收到未知类型的消息: %d! ", static_cast<int>(msg->mtype()));
            conn->shutdown();
        }
    private:
        std::mutex _mutex;
        std::unordered_map<MType, Callback::ptr> _handlers;
    };
}