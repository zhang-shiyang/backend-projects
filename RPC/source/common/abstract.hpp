// =========================================================================
// abstract.hpp —— 抽象接口层（业务与网络的解耦边界）
//
// 【在框架中的位置】
//
//   fields.hpp   → 协议枚举与 JSON 字段名
//   detail.hpp   → 日志 / JSON / UUID 工具
//   abstract.hpp → 本文件：6 个抽象基类 + 3 种回调类型
//   message.hpp  → BaseMessage 的具体子类（RpcRequest 等）
//   net.hpp      → 本文件所有 Base* 的 Muduo 实现 + 工厂类
//   dispatcher.hpp → 消费 MessageCallback 的上层路由
//
// 【核心设计目标】
//
//   实现「业务层与 Muduo 网络库解耦」：
//
//     业务模块（RpcRouter、TopicManager、Requestor、PDManager …）
//         只依赖 BaseConnection / BaseMessage 等抽象类型
//         不直接 #include <muduo/...>
//
//     net.hpp（MuduoServer / MuduoClient / LVProtocol / MuduoConnection）
//         继承本文件的基类，封装 Muduo 的具体实现
//
//   设计模式：接口抽象 + 工厂创建
//     ServerFactory / ClientFactory / ProtocolFactory / ConnectionFactory / BufferFactory
//     均在 net.hpp 中，业务代码通过工厂获取 BaseServer::ptr 等，不 new Muduo 子类
//
// 【分层架构（自上而下）】
//
//   ┌─────────────────────────────────────────────────────────┐
//   │  业务层  RpcRouter / TopicManager / Provider / Requestor │
//   │          只认识 BaseConnection + BaseMessage             │
//   ├─────────────────────────────────────────────────────────┤
//   │  路由层  Dispatcher（MessageCallback 的消费者）          │
//   ├─────────────────────────────────────────────────────────┤
//   │  抽象层  abstract.hpp ← 本文件                         │
//   ├─────────────────────────────────────────────────────────┤
//   │  实现层  net.hpp（Muduo* 子类 + LVProtocol）           │
//   ├─────────────────────────────────────────────────────────┤
//   │  传输层  Muduo TcpServer / TcpClient / Buffer          │
//   └─────────────────────────────────────────────────────────┘
//
// 【抽象类与 net.hpp 实现的对应关系】
//
//   抽象基类          net.hpp 实现类           工厂
//   ─────────────────────────────────────────────────────
//   BaseMessage       JsonMessage 及子类       MessageFactory（message.hpp）
//   BaseBuffer        MuduoBuffer              BufferFactory
//   BaseProtocol      LVProtocol               ProtocolFactory
//   BaseConnection    MuduoConnection          ConnectionFactory
//   BaseServer        MuduoServer              ServerFactory
//   BaseClient        MuduoClient              ClientFactory
//
// 【服务端收到一条消息的完整路径】
//
//   TcpServer 收到字节
//     → MuduoServer::onMessage
//     → BufferFactory 包装为 BaseBuffer
//     → LVProtocol::canProcessed（半包则等待更多数据）
//     → LVProtocol::onMessage → BaseMessage::ptr
//     → MessageCallback（通常绑定 Dispatcher::onMessage）
//     → 业务 Handler（RpcRouter / TopicManager 等）
// =========================================================================
#pragma once
#include <memory>
#include <functional>
#include "fields.hpp"

namespace rpc
{
    // -------------------------------------------------------------------------
    // BaseMessage —— 消息抽象基类
    //
    // 所有业务消息（RPC / 主题 / 服务）的最终公共父类。
    // 具体子类在 message.hpp：JsonMessage → RpcRequest / TopicResponse 等。
    //
    // 一条消息在内存中分为两部分（与 LV 协议布局一致）：
    //
    //   协议头元数据（本类私有字段，不在 JSON body 内）：
    //     · _rid   —— 消息 ID，客户端 UUID 生成，响应原样带回
    //     · _mtype —— 消息类型（MType），Dispatcher 据此路由
    //
    //   协议体（子类 _body，Json::Value）：
    //     · method / parameters / rcode 等，见 fields.hpp 的 KEY_* 宏
    //
    // 子类必须实现的三个纯虚函数：
    //   serialize()   —— _body → JSON 字符串（发送路径）
    //   unserialize() —— JSON 字符串 → _body（接收路径）
    //   check()       —— 校验 _body 字段完整性（见 message.hpp 各子类）
    // -------------------------------------------------------------------------
    class BaseMessage
    {
    public:
        using ptr = std::shared_ptr<BaseMessage>;
        virtual ~BaseMessage() {}
        virtual void setId(const std::string &id) { _rid = id; }
        virtual std::string rid() { return _rid; }
        virtual void setMType(MType mtype) { _mtype = mtype; }
        virtual MType mtype() { return _mtype; }

        virtual std::string serialize() = 0;
        virtual bool unserialize(const std::string &msg) = 0;
        virtual bool check() = 0;

    private:
        MType _mtype;     // 消息类型，LV 协议头部字段，非 JSON body
        std::string _rid; // 消息 ID，Requestor 请求-响应匹配的 key
    };

    // -------------------------------------------------------------------------
    // BaseBuffer —— 接收缓冲区抽象
    //
    // 协议层从缓冲区按字节读取，不关心底层是 Muduo Buffer 还是其他实现。
    // LVProtocol 通过本接口解决 TCP 粘包/半包问题。
    //
    // 方法说明：
    //   readableSize()      —— 当前可读字节总数
    //   peekInt32()         —— 窥视前 4 字节为 int32（不移动读指针）
    //                         canProcessed 用其读取 total_len 判断是否够一条完整消息
    //   retrieveInt32()     —— 丢弃 4 字节（本框架 LV 协议未直接使用）
    //   readInt32()         —— 读取并消费 4 字节 int32（Muduo 自动做网络字节序转换）
    //   retrieveAsString()  —— 读取并消费 len 字节为 string（用于 rid 和 body）
    //
    // 实现类：net.hpp MuduoBuffer（包装 muduo::net::Buffer*，不持有所有权）
    // -------------------------------------------------------------------------
    class BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<BaseBuffer>;
        virtual size_t readableSize() = 0;
        virtual int32_t peekInt32() = 0;
        virtual void retrieveInt32() = 0;
        virtual int32_t readInt32() = 0;
        virtual std::string retrieveAsString(size_t len) = 0;
    };

    // -------------------------------------------------------------------------
    // BaseProtocol —— 应用层协议抽象
    //
    // 负责「字节流 ↔ BaseMessage」的双向转换。
    // 本项目中唯一实现为 net.hpp 的 LVProtocol（Length-Value 变长协议）：
    //
    //   报文格式：
    //     | Len(4B) | mtype(4B) | idlen(4B) | rid | body(JSON) |
    //
    // 三个核心方法：
    //
    //   canProcessed(buf)
    //     判断缓冲区数据是否够一条完整消息（先 peek Len，再比较 readableSize）
    //     不够则 break 等待下次 onMessage 追加数据（半包处理）
    //
    //   onMessage(buf, msg)
    //     前提：canProcessed 已为 true
    //     消费缓冲区 → MessageFactory::create(mtype) → unserialize(body)
    //     → setId / setMType → 输出 BaseMessage::ptr
    //
    //   serialize(msg)
    //     msg->serialize() 得 JSON body → 拼接 Len/mtype/idlen/rid/body → 二进制串
    //
    // 实现类：net.hpp LVProtocol（ProtocolFactory::create()）
    // -------------------------------------------------------------------------
    class BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<BaseProtocol>;
        virtual bool canProcessed(const BaseBuffer::ptr &buf) = 0;
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) = 0;
        virtual std::string serialize(const BaseMessage::ptr &msg) = 0;
    };

    // -------------------------------------------------------------------------
    // BaseConnection —— 连接抽象
    //
    // 代表一条 TCP 连接的业务视图，屏蔽 muduo::TcpConnectionPtr。
    // 业务层通过它发送消息或关闭连接，无需了解 Muduo API。
    //
    // 发送链路：
    //   conn->send(msg)
    //     → MuduoConnection 内部调用 _protocol->serialize(msg)
    //     → _conn->send(binary)  写入 Muduo 发送缓冲区
    //
    // 典型使用场景：
    //   server::RpcRouter::response(conn, ...)     —— 回 RPC 响应
    //   server::TopicManager::pushMessage         —— 向订阅者推送
    //   client::Requestor::send(conn, req, ...)   —— 客户端发请求
    //   Dispatcher 收到未知 mtype 时 conn->shutdown() 断开
    //
    // 实现类：net.hpp MuduoConnection（持有 Protocol + TcpConnection）
    // -------------------------------------------------------------------------
    class BaseConnection
    {
    public:
        using ptr = std::shared_ptr<BaseConnection>;
        virtual void send(const BaseMessage::ptr &msg) = 0; // 内部走 Protocol 序列化后发送
        virtual void shutdown() = 0;                        // 关闭 TCP 连接
        virtual bool connected() = 0;                       // 连接是否仍然存活
    };

    // -------------------------------------------------------------------------
    // 回调类型定义
    //
    // BaseServer / BaseClient 收到 Muduo 网络事件后，转换为 BaseConnection 并
    // 回调上层注册的三个 std::function：
    //
    //   ConnectionCallback(conn)
    //     连接建立时触发（TCP 三次握手完成）
    //     本项目中多数模块未使用，预留扩展
    //
    //   CloseCallback(conn)
    //     连接断开时触发
    //     RegistryServer / TopicServer 用于清理 Provider、Subscriber 等资源
    //
    //   MessageCallback(conn, msg)
    //     收到并解析出一条完整 BaseMessage 后触发
    //     通常绑定 Dispatcher::onMessage，再路由到具体业务 Handler
    //
    // 参数设计：msg 为非 const 引用，允许 Handler 原地修改（实际业务中较少使用）
    // -------------------------------------------------------------------------
    using ConnectionCallback = std::function<void(const BaseConnection::ptr &)>;
    using CloseCallback = std::function<void(const BaseConnection::ptr &)>;
    using MessageCallback = std::function<void(const BaseConnection::ptr &, BaseMessage::ptr &)>;

    // -------------------------------------------------------------------------
    // BaseServer —— 服务端抽象
    //
    // 封装 TCP 服务端生命周期：注册回调 → start() 阻塞运行事件循环。
    //
    // 回调存储在 protected 成员中，由 net.hpp MuduoServer 在对应 Muduo 事件里调用：
    //   onConnection(connected=true)  → _cb_connection
    //   onConnection(connected=false) → _cb_close
    //   onMessage                     → _cb_message
    //
    // 典型用法（rpc_server.hpp）：
    //   auto server = ServerFactory::create(port);
    //   server->setMessageCallback(
    //       std::bind(&Dispatcher::onMessage, _dispatcher.get(), _1, _2));
    //   server->setCloseCallback(onConnShutdown);
    //   server->start();   // 内部 _server.start() + _baseloop.loop() 阻塞
    //
    // 与 BaseClient 的区别：Server 被动接受连接，可管理多条 BaseConnection
    //
    // 实现类：net.hpp MuduoServer（ServerFactory::create(port)）
    // -------------------------------------------------------------------------
    class BaseServer
    {
    public:
        using ptr = std::shared_ptr<BaseServer>;
        virtual void setConnectionCallback(const ConnectionCallback &cb){ _cb_connection = cb;}
        virtual void setCloseCallback(const CloseCallback &cb){ _cb_close = cb;}
        virtual void setMessageCallback(const MessageCallback &cb){ _cb_message = cb;}
        virtual void start() = 0;

    protected:
        ConnectionCallback _cb_connection;
        CloseCallback _cb_close;
        MessageCallback _cb_message;
    };

    // -------------------------------------------------------------------------
    // BaseClient —— 客户端抽象
    //
    // 封装 TCP 客户端：connect() 主动连接，通过 connection() 获取连接对象发消息。
    //
    // 相比 BaseServer 多出的接口：
    //   connect()    —— 连接服务器（MuduoClient 用 CountDownLatch 阻塞到连接建立）
    //   shutdown()   —— 断开连接
    //   send(msg)    —— 便捷发送（内部转调 connection()->send()）
    //   connection() —— 获取 BaseConnection::ptr，供 Requestor 使用
    //   connected()  —— 是否已连接
    //
    // 典型用法（rpc_client.hpp）：
    //   auto client = ClientFactory::create(ip, port);
    //   client->setMessageCallback(bind(&Dispatcher::onMessage, ...));
    //   client->connect();
    //   _requestor->send(client->connection(), req_msg, rsp_msg);
    //
    // 实现类：net.hpp MuduoClient（ClientFactory::create(ip, port)）
    // -------------------------------------------------------------------------
    class BaseClient
    {
    public:
        using ptr = std::shared_ptr<BaseClient>;
        virtual void setConnectionCallback(const ConnectionCallback &cb){ _cb_connection = cb;}
        virtual void setCloseCallback(const CloseCallback &cb){ _cb_close = cb;}
        virtual void setMessageCallback(const MessageCallback &cb){ _cb_message = cb;}
        
        virtual void connect() = 0;
        virtual void shutdown() = 0;
        virtual bool send(const BaseMessage::ptr &) = 0;
        virtual BaseConnection::ptr connection() = 0;
        virtual bool connected() = 0;

    protected:
        ConnectionCallback _cb_connection;
        CloseCallback _cb_close;
        MessageCallback _cb_message;
    };
}