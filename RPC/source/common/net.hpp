/*
 * =========================================================================
 * net.hpp —— 网络实现层（abstract.hpp 的 Muduo 具体实现）
 *
 * 【在框架中的位置】
 *
 *   abstract.hpp → 定义 BaseBuffer / BaseProtocol / BaseConnection / BaseServer / BaseClient
 *   net.hpp      → 本文件：上述接口的 Muduo 实现 + 5 个工厂类
 *   dispatcher.hpp → 消费 MessageCallback，按 mtype 路由（依赖本文件间接引入）
 *
 * 【本文件职责】
 *
 *   1. LV 协议编解码（LVProtocol）—— 解决 TCP 粘包/半包，字节流 ↔ BaseMessage
 *   2. Muduo 适配器（MuduoBuffer / MuduoConnection）—— 屏蔽 Muduo 类型
 *   3. 网络入口（MuduoServer / MuduoClient）—— 事件循环 + 回调桥接
 *   4. 工厂类 —— 业务层通过 ServerFactory / ClientFactory 创建对象，不直接 new Muduo 子类
 *
 * 【类一览】
 *
 *   实现类              工厂                 创建的抽象类型
 *   ─────────────────────────────────────────────────────────
 *   MuduoBuffer         BufferFactory        BaseBuffer::ptr
 *   LVProtocol          ProtocolFactory      BaseProtocol::ptr
 *   MuduoConnection     ConnectionFactory    BaseConnection::ptr
 *   MuduoServer         ServerFactory        BaseServer::ptr
 *   MuduoClient         ClientFactory        BaseClient::ptr
 *
 * 【业务层典型用法】
 *
 *   服务端：auto s = ServerFactory::create(9090);
 *          s->setMessageCallback(bind(&Dispatcher::onMessage, ...));
 *          s->start();   // 阻塞在当前线程
 *
 *   客户端：auto c = ClientFactory::create("127.0.0.1", 9090);
 *          c->setMessageCallback(...);
 *          c->connect(); // 阻塞直到连接建立
 *          c->connection()->send(msg);
 * =========================================================================
 */

#pragma once

#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/Buffer.h>
#include <muduo/base/CountDownLatch.h>
#include <muduo/net/EventLoopThread.h>
#include <muduo/net/TcpClient.h>
#include "detail.hpp"
#include "fields.hpp"
#include "abstract.hpp"
#include "message.hpp"
#include <mutex>
#include <unordered_map>

namespace rpc
{
    // -------------------------------------------------------------------------
    // MuduoBuffer —— BaseBuffer 的 Muduo 实现
    //
    // 包装 muduo::net::Buffer* 指针，不持有所有权（生命周期由 Muduo 管理）。
    // onMessage 收到数据时，用 BufferFactory::create(buf) 临时包装后交给 LVProtocol。
    // Muduo 的 peekInt32 / readInt32 已内置网络字节序 ↔ 主机字节序转换。
    // -------------------------------------------------------------------------
    class MuduoBuffer : public BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<MuduoBuffer>;
        MuduoBuffer(muduo::net::Buffer *buf) : _buf(buf) {}
        virtual size_t readableSize() override { return _buf->readableBytes(); }
        virtual int32_t peekInt32() override { return _buf->peekInt32(); }
        virtual void retrieveInt32() override { return _buf->retrieveInt32(); }
        virtual int32_t readInt32() override { return _buf->readInt32(); }
        virtual std::string retrieveAsString(size_t len) override { return _buf->retrieveAsString(len); }

    private:
        muduo::net::Buffer *_buf; // 非拥有指针，指向 Muduo 回调参数中的 Buffer
    };

    class BufferFactory
    {
    public:
        template <typename... Args>
        static BaseBuffer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoBuffer>(std::forward<Args>(args)...);
        }
    };

    // -------------------------------------------------------------------------
    // LVProtocol —— Length-Value 应用层协议（BaseProtocol 的唯一实现）
    //
    // 【报文格式】（所有多字节整型均为网络字节序）
    //
    //   ┌────────┬─────────┬─────────┬──────────┬─────────────┐
    //   │ Len 4B │ mtype 4B│ idlen 4B│ rid      │ body (JSON) │
    //   └────────┴─────────┴─────────┴──────────┴─────────────┘
    //
    //   Len     = mtype + idlen + rid + body 的字节总数（不含 Len 自身 4 字节）
    //   mtype   = MType 枚举整型值
    //   idlen   = rid 字符串的字节长度
    //   rid     = 请求 ID（UUID，Requestor 匹配用）
    //   body    = msg->serialize() 产出的 JSON 字符串
    //
    // 【粘包/半包处理】
    //   canProcessed：先 peek Len，判断 readableSize >= Len + 4
    //   onMessage 循环：while 缓冲区够一条就解析，不够则 break 等下次数据到达
    //
    // 【反序列化流程】（onMessage）
    //   read Len → read mtype → read idlen → read rid → read body
    //   → MessageFactory::create(mtype) → unserialize(body) → setId/setMType
    // -------------------------------------------------------------------------
    class LVProtocol : public BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<LVProtocol>;

        // 判断缓冲区是否已收到至少一条完整消息（半包时返回 false，等待更多数据）
        virtual bool canProcessed(const BaseBuffer::ptr &buf) override
        {
            if (buf->readableSize() < lenFieldsLength)
            {
                return false;
            }
            int32_t total_len = buf->peekInt32();
            DLOG("total_len:%d", total_len);
            if (buf->readableSize() < (total_len + lenFieldsLength))
            {
                return false;
            }
            return true;
        }

        // 从缓冲区消费一条完整消息，输出 BaseMessage::ptr
        // 前提：canProcessed 已返回 true
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) override
        {
            int32_t total_len = buf->readInt32();  // Len 字段
            MType mtype = (MType)buf->readInt32(); // 消息类型
            int32_t idlen = buf->readInt32();      // rid 字符串长度
            // body 长度 = 总长 - mtype字段 - idlen字段 - rid实际长度
            int32_t body_len = total_len - idlen - idlenFieldsLength - mtypeFieldsLength;
            std::string id = buf->retrieveAsString(idlen);
            std::string body = buf->retrieveAsString(body_len);
            msg = MessageFactory::create(mtype);
            if (msg.get() == nullptr)
            {
                ELOG("消息类型错误, 构造消息对象失败！");
                return false;
            }
            bool ret = msg->unserialize(body);
            if (ret == false)
            {
                ELOG("消息正文反序列化失败！");
                return false;
            }
            msg->setId(id);
            msg->setMType(mtype);
            return true;
        }

        // 将 BaseMessage 打包为可发送的二进制字符串
        virtual std::string serialize(const BaseMessage::ptr &msg) override
        {
            std::string body = msg->serialize(); // JSON body
            std::string id = msg->rid();
            auto mtype = htonl((int32_t)msg->mtype());
            int32_t idlen = htonl(id.size());
            int32_t h_total_len = mtypeFieldsLength + idlenFieldsLength + id.size() + body.size();
            int32_t n_total_len = htonl(h_total_len);
            DLOG("h_total_len:%d", h_total_len);
            std::string result;
            result.reserve(h_total_len);
            result.append((char *)&n_total_len, lenFieldsLength);
            result.append((char *)&mtype, mtypeFieldsLength);
            result.append((char *)&idlen, idlenFieldsLength);
            result.append(id);
            result.append(body);
            return result;
        }

    private:
        static const size_t lenFieldsLength = 4;   // Len 字段固定 4 字节
        static const size_t mtypeFieldsLength = 4; // mtype 字段固定 4 字节
        static const size_t idlenFieldsLength = 4; // idlen 字段固定 4 字节
    };

    class ProtocolFactory
    {
    public:
        template <typename... Args>
        static BaseProtocol::ptr create(Args &&...args)
        {
            return std::make_shared<LVProtocol>(std::forward<Args>(args)...);
        }
    };

    // -------------------------------------------------------------------------
    // MuduoConnection —— BaseConnection 的 Muduo 实现
    //
    // 组合 BaseProtocol + TcpConnectionPtr，是业务层「发消息/关连接」的入口。
    //
    //   send(msg)  → _protocol->serialize(msg) → _conn->send(binary)
    //
    // 每条 TCP 连接对应一个 MuduoConnection 实例：
    //   · Server 端：_conns 映射表管理（支持多连接）
    //   · Client 端：_conn 单成员持有（单连接）
    // -------------------------------------------------------------------------
    class MuduoConnection : public BaseConnection
    {
    public:
        using ptr = std::shared_ptr<MuduoConnection>;

        MuduoConnection(const muduo::net::TcpConnectionPtr &conn, const BaseProtocol::ptr &protocol)
            : _protocol(protocol), _conn(conn) {}

        virtual void send(const BaseMessage::ptr &msg) override
        {
            std::string body = _protocol->serialize(msg);
            _conn->send(body);
        }
        virtual void shutdown() override
        {
            _conn->shutdown();
        }
        virtual bool connected() override
        {
            return _conn->connected();
        }

    private:
        BaseProtocol::ptr _protocol;
        muduo::net::TcpConnectionPtr _conn;
    };

    class ConnectionFactory
    {
    public:
        template <typename... Args>
        static BaseConnection::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoConnection>(std::forward<Args>(args)...);
        }
    };


    // -------------------------------------------------------------------------
    // MuduoServer —— BaseServer 的 Muduo 实现（TCP 服务端）
    //
    // 【线程模型】
    //   单线程 EventLoop（_baseloop），start() 中 loop() 阻塞当前线程。
    //   所有连接的 IO 和回调在同一线程执行（与 Muduo 默认单线程模式一致）。
    //
    // 【连接管理】
    //   _conns：TcpConnectionPtr → BaseConnection::ptr 映射表
    //   onConnection(建立) → 创建 MuduoConnection 插入映射 → _cb_connection
    //   onConnection(断开) → 从映射移除 → _cb_close
    //
    // 【消息处理循环】（onMessage，与 MuduoClient 逻辑相同）
    //   while(true):
    //     canProcessed? → 否：检查超 64KB 则断开，否则 break 等半包
    //     onMessage 解析 → 失败则断开
    //     查 _conns 得 BaseConnection → 调用 _cb_message（通常 Dispatcher）
    //
    // 【使用方】rpc_server.hpp 中 RpcServer / RegistryServer / TopicServer
    // -------------------------------------------------------------------------
    class MuduoServer : public BaseServer
    {
    public:
        using ptr = std::shared_ptr<MuduoServer>;
        MuduoServer(int port)
            : _server(&_baseloop, muduo::net::InetAddress("0.0.0.0", port), "MuduoServer",
                      muduo::net::TcpServer::kReusePort),
              _protocol(ProtocolFactory::create()) {}

        virtual void start()
        {
            _server.setConnectionCallback(std::bind(&MuduoServer::onConnection, this, std::placeholders::_1));
            _server.setMessageCallback(std::bind(&MuduoServer::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _server.start();  // 开始 listen
            _baseloop.loop(); // 阻塞：事件循环（直到进程退出）
        }

    private:
        // Muduo 连接建立/断开回调 → 转换为 BaseConnection 通知上层
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                auto muduo_conn = ConnectionFactory::create(conn, _protocol);
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    _conns.insert(std::make_pair(conn, muduo_conn));
                }
                if (_cb_connection)
                    _cb_connection(muduo_conn);
            }
            else
            {
                std::cout << "连接断开! \n";
                BaseConnection::ptr muduo_conn;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _conns.find(conn);
                    if (it == _conns.end())
                    {
                        return;
                    }
                    muduo_conn = it->second;
                    _conns.erase(conn);
                }
                if (_cb_close)
                    _cb_close(muduo_conn);
            }
        }

        // Muduo 收到数据回调 → LV 协议解析 → 可能一次解析多条（粘包）
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {   
                // 半包：数据不够一条完整消息
                if (_protocol->canProcessed(base_buf) == false)
                {
                    if (base_buf->readableSize() > maxDataSize)
                    {
                        conn->shutdown();
                        ELOG("缓冲区中数据过大！");
                        return;
                    }
                    DLOG("数据量不足！");
                    break;
                }
                DLOG("缓冲区中数据可处理！");
                BaseMessage::ptr msg;
                bool ret = _protocol->onMessage(base_buf, msg);
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                DLOG("消息反序列化成功！");
                BaseConnection::ptr base_conn;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _conns.find(conn);
                    if (it == _conns.end())
                    {
                        conn->shutdown();
                        return;
                    }
                    base_conn = it->second;
                }
                DLOG("调用回调函数进行消息处理！");
                if (_cb_message)
                    _cb_message(base_conn, msg);
            }
        }

    private:
        const size_t maxDataSize = (1 << 16);  // 64KB，半包超过此大小视为异常并断开
        BaseProtocol::ptr _protocol;
        muduo::net::EventLoop _baseloop;
        muduo::net::TcpServer _server;
        std::mutex _mutex;
        std::unordered_map<muduo::net::TcpConnectionPtr, BaseConnection::ptr> _conns;
    };

    class ServerFactory
    {
    public:
        template <typename... Args>
        static BaseServer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoServer>(std::forward<Args>(args)...);
        }
    };

    // -------------------------------------------------------------------------
    // MuduoClient —— BaseClient 的 Muduo 实现（TCP 客户端）
    //
    // 【与 MuduoServer 的关键差异】
    //
    //   项目         MuduoServer              MuduoClient
    //   ─────────────────────────────────────────────────────────────
    //   EventLoop    主线程 _baseloop         独立 EventLoopThread
    //   连接数       多连接 _conns 映射       单连接 _conn
    //   connect()    无（被动 accept）        主动连接 + CountDownLatch 阻塞等待
    //   start()      loop() 阻塞              connect() 阻塞到握手完成
    //
    // 【connect() 同步机制】
    //   _downlatch(1) 初始为 1
    //   onConnection(建立) → countDown() 唤醒 wait()
    //   保证 connect() 返回时 _conn 已可用
    //
    // 【使用方】rpc_client.hpp 中 RpcClient / RegistryClient / TopicClient 等
    // -------------------------------------------------------------------------
    class MuduoClient : public BaseClient
    {
    public:
        using ptr = std::shared_ptr<MuduoClient>;

        MuduoClient(const std::string &sip, int sport)
            : _protocol(ProtocolFactory::create()),
              _baseloop(_loopthread.startLoop()),
              _downlatch(1),
              _client(_baseloop, muduo::net::InetAddress(sip, sport), "MuduoClient") {}

        virtual void connect() override
        {
            DLOG("设置回调函数,连接服务器");
            _client.setConnectionCallback(std::bind(&MuduoClient::onConnection, this, std::placeholders::_1));
            _client.setMessageCallback(std::bind(&MuduoClient::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _client.connect();
            _downlatch.wait(); // 阻塞直到 onConnection 中 countDown
            DLOG("连接服务器成功！");
        }
        virtual void shutdown() override
        {
            _client.disconnect();
        }
        virtual bool send(const BaseMessage::ptr &msg) override
        {
            if (connected() == false)
            {
                ELOG("连接已断开！");
                return false;
            }
            _conn->send(msg);
            return true;
        }
        virtual BaseConnection::ptr connection() override
        {
            return _conn;
        }
        virtual bool connected()
        {
            return (_conn && _conn->connected());
        }

    private:
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                _downlatch.countDown(); // 计数--, 为0时唤醒阻塞
                _conn = ConnectionFactory::create(conn, _protocol);
            }
            else
            {
                std::cout << "连接断开!\n";
                _conn.reset();
            }
        }

        // 消息解析逻辑与 MuduoServer::onMessage 相同，但直接用 _conn 回调
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {
                if (_protocol->canProcessed(base_buf) == false)
                {
                    if (base_buf->readableSize() > maxDataSize)
                    {
                        conn->shutdown();
                        ELOG("缓冲区中数据过大！");
                        return;
                    }
                    DLOG("数据量不足！");
                    break;
                }
                DLOG("缓冲区中数据可处理！");
                BaseMessage::ptr msg;
                bool ret = _protocol->onMessage(base_buf, msg);
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                DLOG("缓冲区中数据解析完毕，调用回调函数进行处理！");
                if (_cb_message)
                    _cb_message(_conn, msg);
            }
        }

    private:
        const size_t maxDataSize = (1 << 16);
        BaseProtocol::ptr _protocol;
        BaseConnection::ptr _conn;
        muduo::CountDownLatch _downlatch;
        muduo::net::EventLoopThread _loopthread;
        muduo::net::EventLoop *_baseloop;
        muduo::net::TcpClient _client;
    };

    class ClientFactory
    {
    public:
        template <typename... Args>
        static BaseClient::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoClient>(std::forward<Args>(args)...);
        }
    };
}