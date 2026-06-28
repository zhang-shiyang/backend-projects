#pragma once
#include "net.hpp"
#include "message.hpp"

namespace rpc
{
    // 回调基类，定义消息处理统一入口
    // 用于存放不同消息类型对应的处理回调，由分发器统一调用
    class Callback
    {
    public:
        using ptr = std::shared_ptr<Callback>;

        // 消息处理纯虚接口  :conn 收到消息对应的连接对象  msg 收到的原始消息基类指针
        virtual void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) = 0;
    };

    // 模板回调子类，做消息类型强转适配
    // T 具体业务消息类型（RpcRequest、TopicRequest等）
    // 接收基类消息指针，动态强转为指定派生类型，再执行用户注册的业务回调
    template <class T>
    class CallbackT : public Callback
    {
    public:
        using ptr = std::shared_ptr<CallbackT<T>>;

        // 用户自定义业务回调类型：连接 + 具体类型消息
        using MessageCallback = std::function<void(const BaseConnection::ptr &conn, std::shared_ptr<T> &msg)>;

        // 构造：保存外部传入的业务处理函数  :handler 业务层消息处理回调
        CallbackT(const MessageCallback &handler) : _handler(handler) {}

        // 重写基类消息入口：完成消息类型转换，调用业务回调
        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) override
        {
            // 基类智能指针向下转型为具体消息类型
            auto type_msg = std::dynamic_pointer_cast<T>(msg);
            _handler(conn, type_msg);
        }

    private:
        MessageCallback _handler; // 存储用户注册的业务处理回调
    };

    // Dispatcher —— 消息分发器
    // 每个 Server / Client 实例通常持有一个 Dispatcher::ptr，
    // 在构造时 registerHandler 注册本模块关心的 mtype，再将 onMessage 绑定到网络回调
    // 核心作用：根据消息类型MType路由到对应注册的处理函数
    class Dispatcher
    {
    public:
        using ptr = std::shared_ptr<Dispatcher>;

        // 注册指定消息类型对应的业务处理回调（线程安全）
        template <typename T>
        void registerHandler(MType mtype, const typename CallbackT<T>::MessageCallback &handler)
        {
            std::unique_lock<std::mutex> lock(_mutex);
            // 包装为类型适配回调对象，存入映射表
            auto cb = std::make_shared<CallbackT<T>>(handler);
            _handlers.insert(std::make_pair(mtype, cb));
        }

        // 网络层消息统一分发入口
        // 根据消息内部MType查找注册的回调执行处理；无注册处理器则打印错误并断开连接
        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg)
        {
            std::unique_lock<std::mutex> lock(_mutex);
            auto it = _handlers.find(msg->mtype());
            if (it != _handlers.end())
            {
                return it->second->onMessage(conn, msg);
            }
            // 未注册该消息类型处理器，判定异常报文，断开连接
            ELOG("收到未知类型的消息: %d! ", static_cast<int>(msg->mtype()));
            conn->shutdown();
        }

    private:
        std::mutex _mutex;                                  // 保护处理器映射表多线程读写安全
        std::unordered_map<MType, Callback::ptr> _handlers; // 消息类型 → 回调处理器映射表
    };
}