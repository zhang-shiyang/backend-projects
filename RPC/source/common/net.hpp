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
    // 对muduo::Buffer做封装，适配上层统一BaseBuffer抽象接口
    class MuduoBuffer : public BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<MuduoBuffer>;
        // 构造：绑定外部muduo缓冲区（非所有权）
        MuduoBuffer(muduo::net::Buffer *buf) : _buf(buf) {}
        // 获取可读字节总数
        virtual size_t readableSize() override
        {
            return _buf->readableBytes();
        }
        // 查看头部int32，不弹出数据
        virtual int32_t peekInt32() override
        {
            return _buf->peekInt32();
        }
        // 弹出头部int32，不返回值
        virtual void retrieveInt32() override
        {
            return _buf->retrieveInt32();
        }
        // 读取并弹出头部int32
        virtual int32_t readInt32() override
        {
            return _buf->readInt32();
        }
        // 读取指定长度字符串并弹出数据
        virtual std::string retrieveAsString(size_t len) override { return _buf->retrieveAsString(len); }

    private:
        muduo::net::Buffer *_buf; // 外部缓冲区指针，本类不管理生命周期
    };

    // MuduoBuffer工厂，统一创建接口
    class BufferFactory
    {
    public:
        template <typename... Args>
        static BaseBuffer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoBuffer>(std::forward<Args>(args)...);
        }
    };

    // 自定义LV长度协议解析器：总长度+消息类型+请求ID长度+请求ID+消息体
    class LVProtocol : public BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<LVProtocol>;

        // 判断缓冲区是否存在一条完整消息（解决粘包半包）
        virtual bool canProcessed(const BaseBuffer::ptr &buf) override
        {
            // 不足4字节长度头，直接半包
            if (buf->readableSize() < lenFieldsLength)
            {
                return false;
            }
            int32_t total_len = buf->peekInt32();
            DLOG("total_len:%d", total_len);
            // 总可读字节 < 长度头+消息整体长度，数据不全
            if (buf->readableSize() < (total_len + lenFieldsLength))
            {
                return false;
            }
            return true;
        }

        // 从缓冲区取出一条完整消息，反序列化为Message对象
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) override
        {
            int32_t total_len = buf->readInt32();  // 读取整条消息负载总长度
            MType mtype = (MType)buf->readInt32(); // 消息类型
            int32_t idlen = buf->readInt32();      // 请求ID字符串长度
            // 计算消息体长度 = 总负载 - 类型字段 - ID长度字段 - ID本身长度
            int32_t body_len = total_len - mtypeFieldsLength - idlen - idlenFieldsLength;
            std::string id = buf->retrieveAsString(idlen);
            std::string body = buf->retrieveAsString(body_len);

            // 根据类型创建对应消息实例
            msg = MessageFactory::create(mtype);
            if (msg.get() == nullptr)
            {
                ELOG("消息类型错误, 构造消息对象失败！");
                return false;
            }
            // JSON反序列化填充消息体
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

        // 将消息对象序列化为符合LV协议的二进制发送串
        virtual std::string serialize(const BaseMessage::ptr &msg) override
        {
            std::string body = msg->serialize(); // // 消息体JSON序列化
            std::string id = msg->rid();
            // 网络字节序转换
            auto mtype = htonl((int32_t)msg->mtype());
            int32_t idlen = htonl(id.size());
            // 计算负载总长度（不含最前面4字节总长度头）
            int32_t h_total_len = mtypeFieldsLength + idlenFieldsLength + id.size() + body.size();
            int32_t n_total_len = htonl(h_total_len);
            DLOG("h_total_len:%d", h_total_len);

            std::string result;
            result.reserve(h_total_len); // 预分配内存减少扩容
            // 按协议顺序拼接字段
            result.append((char *)&n_total_len, lenFieldsLength);
            result.append((char *)&mtype, mtypeFieldsLength);
            result.append((char *)&idlen, idlenFieldsLength);
            result.append(id);
            result.append(body);
            return result;
        }

    private:
        static const size_t lenFieldsLength = 4;   // 最外层总长度字段 4字节
        static const size_t mtypeFieldsLength = 4; // 消息类型字段 4字节
        static const size_t idlenFieldsLength = 4; // 请求ID长度字段 4字节
    };

    // LV协议工厂
    class ProtocolFactory
    {
    public:
        template <typename... Args>
        static BaseProtocol::ptr create(Args &&...args)
        {
            return std::make_shared<LVProtocol>(std::forward<Args>(args)...);
        }
    };

    // 封装muduo连接对象，适配上层BaseConnection抽象接口
    class MuduoConnection : public BaseConnection
    {
    public:
        using ptr = std::shared_ptr<MuduoConnection>;

        // 构造：绑定muduo原生连接+协议解析器
        MuduoConnection(const muduo::net::TcpConnectionPtr &conn, const BaseProtocol::ptr &protocol)
            : _protocol(protocol), _conn(conn) {}

        // 发送消息，内部完成协议打包发送
        virtual void send(const BaseMessage::ptr &msg) override
        {
            std::string body = _protocol->serialize(msg);
            _conn->send(body);
        }

        // 半关闭连接
        virtual void shutdown() override
        {
            _conn->shutdown();
        }

        // 判断连接是否存活
        virtual bool connected() override
        {
            return _conn->connected();
        }

    private:
        BaseProtocol::ptr _protocol;        // 协议解析对象
        muduo::net::TcpConnectionPtr _conn; // muduo原生连接
    };

    // 连接对象工厂
    class ConnectionFactory
    {
    public:
        template <typename... Args>
        static BaseConnection::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoConnection>(std::forward<Args>(args)...);
        }
    };

    // 基于muduo封装RPC服务端，实现BaseServer抽象
    class MuduoServer : public BaseServer
    {
    public:
        using ptr = std::shared_ptr<MuduoServer>;

        // 构造服务端  :port 监听端口
        MuduoServer(int port)
            : _server(&_baseloop, muduo::net::InetAddress("0.0.0.0", port), "MuduoServer",
                      muduo::net::TcpServer::kReusePort),
              _protocol(ProtocolFactory::create()) {}

        // 启动服务：注册回调、开启监听、启动事件循环（阻塞）
        virtual void start()
        {
            // 注册连接建立/断开回调
            _server.setConnectionCallback(std::bind(&MuduoServer::onConnection, this, std::placeholders::_1));
            // 注册收到数据回调
            _server.setMessageCallback(std::bind(&MuduoServer::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _server.start();  // 启动listen监听
            _baseloop.loop(); // 主线程进入事件循环，阻塞运行
        }

    private:
        // 连接建立/断开回调入口  :conn muduo原生连接
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                // 封装为自定义连接存入管理表
                auto muduo_conn = ConnectionFactory::create(conn, _protocol);
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    _conns.insert(std::make_pair(conn, muduo_conn));
                }
                // 触发上层连接建立回调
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
                // 触发上层连接关闭回调
                if (_cb_close)
                    _cb_close(muduo_conn);
            }
        }

        // 收到网络数据回调：循环解析多条消息，处理粘包  : conn 对应连接  buf 收到数据缓冲区
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {
                // 半包不足一条消息，退出循环等待后续数据
                if (_protocol->canProcessed(base_buf) == false)
                {
                    // 缓冲区数据超限判定异常，断开防攻击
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
                // 协议解析出错，断开非法连接
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                DLOG("消息反序列化成功！");
                // 查找连接对象，向上分发消息回调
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
        const size_t maxDataSize = (1 << 16);                                         // 最大单连接缓存上限64KB
        BaseProtocol::ptr _protocol;                                                  // 协议解析实例
        muduo::net::EventLoop _baseloop;                                              // 服务端主线程事件循环
        muduo::net::TcpServer _server;                                                // muduo原生Tcp服务
        std::mutex _mutex;                                                            // 连接表互斥锁
        std::unordered_map<muduo::net::TcpConnectionPtr, BaseConnection::ptr> _conns; // 所有在线连接管理
    };

    // 服务端工厂
    class ServerFactory
    {
    public:
        template <typename... Args>
        static BaseServer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoServer>(std::forward<Args>(args)...);
        }
    };

    // 基于muduo封装RPC客户端，实现BaseClient抽象
    class MuduoClient : public BaseClient
    {
    public:
        using ptr = std::shared_ptr<MuduoClient>;

        // 构造客户端  :sip 服务端IP  sport 服务端端口
        MuduoClient(const std::string &sip, int sport)
            : _protocol(ProtocolFactory::create()),
              _baseloop(_loopthread.startLoop()),
              _downlatch(1),
              _client(_baseloop, muduo::net::InetAddress(sip, sport), "MuduoClient") {}

        // 发起连接，阻塞等待连接建立完成再返回
        virtual void connect() override
        {
            DLOG("设置回调函数,连接服务器");
            // 注册连接回调
            _client.setConnectionCallback(std::bind(&MuduoClient::onConnection, this, std::placeholders::_1));
            // 注册消息回调
            _client.setMessageCallback(std::bind(&MuduoClient::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _client.connect();
            _downlatch.wait(); // 阻塞直到连接成功计数器归零
            DLOG("连接服务器成功！");
        }

        // 断开服务端连接
        virtual void shutdown() override
        {
            _client.disconnect();
        }

        // 发送消息  ：msg 待发送消息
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

        // 获取当前连接对象
        virtual BaseConnection::ptr connection() override
        {
            return _conn;
        }

        // 判断连接是否正常
        virtual bool connected()
        {
            return (_conn && _conn->connected());
        }

    private:
        // 客户端连接建立/断开回调
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                _downlatch.countDown(); // 唤醒connect阻塞等待
                _conn = ConnectionFactory::create(conn, _protocol);
            }
            else
            {
                std::cout << "连接断开!\n";
                _conn.reset();
            }
        }

        // 客户端收数据回调，循环解析多条消息处理粘包
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {
                if (_protocol->canProcessed(base_buf) == false)
                {
                    // 数据超限判定异常断开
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
                // 协议非法断开连接
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                DLOG("缓冲区中数据解析完毕，调用回调函数进行处理！");
                // 向上分发消息回调
                if (_cb_message)
                    _cb_message(_conn, msg);
            }
        }

    private:
        const size_t maxDataSize = (1 << 16);    // 单连接最大缓存64KB
        BaseProtocol::ptr _protocol;             // 协议解析器
        BaseConnection::ptr _conn;               // 当前客户端连接
        muduo::CountDownLatch _downlatch;        // 连接同步等待器
        muduo::net::EventLoopThread _loopthread; // 客户端独立事件循环线程
        muduo::net::EventLoop *_baseloop;        // 循环指针
        muduo::net::TcpClient _client;           // muduo原生客户端
    };

    // 客户端工厂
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