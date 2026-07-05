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
    // 对muduo原生缓冲区封装，实现BaseBuffer抽象接口
    // 设计目的：屏蔽muduo底层Buffer细节，协议层只依赖统一抽象，方便后期替换网络库
    class MuduoBuffer : public BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<MuduoBuffer>;

        // 构造函数，绑定外部muduo缓冲区（仅借用指针，不接管生命周期） :buf muduo消息回调传入的Buffer指针
        MuduoBuffer(muduo::net::Buffer *buf) : _buf(buf) {}

        // 获取缓冲区当前可读总字节数
        virtual size_t readableSize() override
        {
            return _buf->readableBytes();
        }

        // 查看缓冲区头部4字节int32，不消费数据
        virtual int32_t peekInt32() override
        {
            return _buf->peekInt32();
        }

        // 丢弃缓冲区头部4字节int32，不返回数值
        virtual void retrieveInt32() override
        {
            return _buf->retrieveInt32();
        }

        // 读取并消费缓冲区头部4字节int32
        virtual int32_t readInt32() override
        {
            return _buf->readInt32();
        }

        // 读取指定长度字节并消费，转为字符串返回
        virtual std::string retrieveAsString(size_t len) override
        {
            return _buf->retrieveAsString(len);
        }

    private:
        muduo::net::Buffer *_buf; // 外部缓冲区指针，本类不负责内存释放
    };

    //  MuduoBuffer工厂类，统一生成抽象缓冲区对象
    class BufferFactory
    {
    public:
        template <typename... Args>
        static BaseBuffer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoBuffer>(std::forward<Args>(args)...);
        }
    };

    // LV长度前缀协议实现，解决TCP粘包半包问题
    // 报文整体格式：[总长度4B][消息类型4B][RID长度4B][RID字符串][JSON消息体]
    class LVProtocol : public BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<LVProtocol>;

        // 检测缓冲区是否已经集齐一条完整报文  :buf 抽象缓冲区对象
        virtual bool canProcessed(const BaseBuffer::ptr &buf) override
        {
            // 连最基础4字节长度头都不足，直接判定半包
            if (buf->readableSize() < lenFieldsLength)
            {
                return false;
            }
            int32_t total_len = buf->peekInt32();
            // DLOG("total_len:%d", total_len);
            // 可读总字节 < 长度头 + 消息负载总长度，数据不完整
            if (buf->readableSize() < (total_len + lenFieldsLength))
            {
                return false;
            }
            return true;
        }

        // 从缓冲区取出一条完整报文，解析并构造BaseMessage消息对象
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) override
        {
            int32_t total_len = buf->readInt32();  // 读取消息负载总长度（不含自身4字节长度头）
            MType mtype = (MType)buf->readInt32(); // 读取消息类型枚举
            int32_t idlen = buf->readInt32();      // 读取RID字符串字节长度
            // 计算JSON消息体长度：总负载减去前面三个固定字段与RID长度
            int32_t body_len = total_len - mtypeFieldsLength - idlen - idlenFieldsLength;
            std::string id = buf->retrieveAsString(idlen);
            std::string body = buf->retrieveAsString(body_len);

            // 根据消息类型创建对应具体消息实例
            msg = MessageFactory::create(mtype);
            if (msg.get() == nullptr)
            {
                ELOG("消息类型错误, 构造消息对象失败！");
                return false;
            }
            // JSON字符串反序列化填充消息内部_body成员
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

        // 将消息对象打包为LV协议二进制字符串，用于网络发送  : msg 待发送消息对象
        virtual std::string serialize(const BaseMessage::ptr &msg) override
        {
            std::string body = msg->serialize(); // 消息对象序列化为JSON字符串
            std::string id = msg->rid();
            // 转换为网络大端字节序，跨平台兼容
            auto mtype = htonl((int32_t)msg->mtype());
            int32_t idlen = htonl(id.size());
            // 计算负载总长度（不包含最前面4字节总长度字段）
            int32_t h_total_len = mtypeFieldsLength + idlenFieldsLength + id.size() + body.size();
            int32_t n_total_len = htonl(h_total_len);
            // DLOG("h_total_len:%d", h_total_len);

            std::string result;
            result.reserve(h_total_len); // 预分配内存，避免多次扩容拷贝
            // 严格按照协议顺序拼接所有字段
            result.append((char *)&n_total_len, lenFieldsLength);
            result.append((char *)&mtype, mtypeFieldsLength);
            result.append((char *)&idlen, idlenFieldsLength);
            result.append(id);
            result.append(body);
            return result;
        }

    private:
        static const size_t lenFieldsLength = 4;   // 报文头部总长度字段，固定4字节
        static const size_t mtypeFieldsLength = 4; // 消息类型字段，固定4字节
        static const size_t idlenFieldsLength = 4; // RID长度字段，固定4字节
    };

    // LV协议工厂，统一创建协议解析实例
    class ProtocolFactory
    {
    public:
        template <typename... Args>
        static BaseProtocol::ptr create(Args &&...args)
        {
            return std::make_shared<LVProtocol>(std::forward<Args>(args)...);
        }
    };

    // 封装muduo原生TcpConnection，实现BaseConnection连接抽象
    // 隔离底层网络库细节，上层业务只调用统一发送、关闭、状态查询接口
    class MuduoConnection : public BaseConnection
    {
    public:
        using ptr = std::shared_ptr<MuduoConnection>;

        // 构造：绑定muduo原生连接与协议解析器
        MuduoConnection(const muduo::net::TcpConnectionPtr &conn, const BaseProtocol::ptr &protocol)
            : _protocol(protocol), _conn(conn) {}

        // 发送消息：内部自动完成消息协议打包并调用底层发送接口
        virtual void send(const BaseMessage::ptr &msg) override
        {
            std::string body = _protocol->serialize(msg);
            _conn->send(body);
        }

        // 半关闭当前TCP连接
        virtual void shutdown() override
        {
            _conn->shutdown();
        }

        // 查询连接是否处于正常连接状态
        virtual bool connected() override
        {
            return _conn->connected();
        }

    private:
        BaseProtocol::ptr _protocol;        // 协议解析器实例
        muduo::net::TcpConnectionPtr _conn; // muduo原生连接对象
    };

    //  连接对象工厂，统一生成BaseConnection抽象连接
    class ConnectionFactory
    {
    public:
        template <typename... Args>
        static BaseConnection::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoConnection>(std::forward<Args>(args)...);
        }
    };

    // 基于muduo封装RPC服务端，实现BaseServer抽象接口
    // 能力：管理所有客户端连接、注册三层回调、接收数据分包解析、向上分发消息
    class MuduoServer : public BaseServer
    {
    public:
        using ptr = std::shared_ptr<MuduoServer>;

        // 构造RPC服务端  :port 监听端口
        MuduoServer(int port)
            : _server(&_baseloop, muduo::net::InetAddress("0.0.0.0", port), "MuduoServer",
                      muduo::net::TcpServer::kReusePort),
              _protocol(ProtocolFactory::create()) {}

        // 启动服务：注册回调、开启端口监听、启动事件循环（阻塞运行）
        virtual void start()
        {
            // 注册连接建立/断开回调
            _server.setConnectionCallback(std::bind(&MuduoServer::onConnection, this, std::placeholders::_1));
            // 注册数据到达回调
            _server.setMessageCallback(std::bind(&MuduoServer::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _server.start();  // 开启端口监听
            _baseloop.loop(); // 主线程进入事件循环，持续阻塞运行
        }

    private:
        // 连接建立/断开事件回调函数  :conn muduo原生连接智能指针
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                // 封装为自定义连接存入全局连接管理表
                auto muduo_conn = ConnectionFactory::create(conn, _protocol);
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    _conns.insert(std::make_pair(conn, muduo_conn));
                }
                // 触发上层注册的连接建立回调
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
                // 触发上层注册的连接关闭回调
                if (_cb_close)
                    _cb_close(muduo_conn);
            }
        }

        // 网络数据到达回调，循环解析多条消息处理TCP粘包问题   :conn 数据归属的原生连接  buf 收到的原始缓冲区
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {
                // 缓冲区不足一条完整消息，退出循环等待后续数据
                if (_protocol->canProcessed(base_buf) == false)
                {
                    // 缓冲区数据超限判定为异常攻击，主动断开连接防护
                    if (base_buf->readableSize() > maxDataSize)
                    {
                        conn->shutdown();
                        ELOG("缓冲区中数据过大！");
                        return;
                    }
                    // DLOG("数据量不足！");
                    break;
                }
                // DLOG("缓冲区中数据可处理！");
                BaseMessage::ptr msg;
                bool ret = _protocol->onMessage(base_buf, msg);
                // 报文格式非法，断开恶意连接
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                // DLOG("消息反序列化成功！");
                // 查找对应封装连接对象，向上分发消息回调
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
                // DLOG("调用回调函数进行消息处理！");
                if (_cb_message)
                    _cb_message(base_conn, msg);
            }
        }

    private:
        const size_t maxDataSize = (1 << 16);                                         // 单连接最大缓冲区上限 64KB
        BaseProtocol::ptr _protocol;                                                  // 全局协议解析实例
        muduo::net::EventLoop _baseloop;                                              // 服务端主线程事件循环
        muduo::net::TcpServer _server;                                                // muduo原生Tcp服务对象
        std::mutex _mutex;                                                            // 连接表多线程互斥锁
        std::unordered_map<muduo::net::TcpConnectionPtr, BaseConnection::ptr> _conns; // 在线连接管理哈希表
    };

    // 服务端工厂类，统一创建RPC服务端实例
    class ServerFactory
    {
    public:
        template <typename... Args>
        static BaseServer::ptr create(Args &&...args)
        {
            return std::make_shared<MuduoServer>(std::forward<Args>(args)...);
        }
    };

    // 基于muduo封装RPC客户端，实现BaseClient抽象接口
    // 特性：独立事件循环线程、同步阻塞等待连接建立、收发RPC报文、注册消息回调
    class MuduoClient : public BaseClient
    {
    public:
        using ptr = std::shared_ptr<MuduoClient>;

        // 构造RPC客户端  :sip 服务端IP地址  sport 服务端监听端口
        MuduoClient(const std::string &sip, int sport)
            : _protocol(ProtocolFactory::create()),
              _baseloop(_loopthread.startLoop()),
              _downlatch(1),
              _client(_baseloop, muduo::net::InetAddress(sip, sport), "MuduoClient") {}

        // 发起连接，阻塞直到连接建立成功才返回
        virtual void connect() override
        {
            DLOG("设置回调函数,连接服务器");
            // 注册连接状态变更回调
            _client.setConnectionCallback(std::bind(&MuduoClient::onConnection, this, std::placeholders::_1));
            // 注册消息接收回调
            _client.setMessageCallback(std::bind(&MuduoClient::onMessage, this,
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            _client.connect();
            _downlatch.wait(); // 阻塞等待连接成功，计数器归零唤醒
            DLOG("连接服务器成功！");
        }

        // 主动断开与服务端连接
        virtual void shutdown() override
        {
            _client.disconnect();
        }

        // 向服务端发送消息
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

        // 获取当前持有的连接对象，供上层请求管理器使用
        virtual BaseConnection::ptr connection() override
        {
            return _conn;
        }

        // 判断当前客户端是否处于有效连接状态
        virtual bool connected()
        {
            return (_conn && _conn->connected());
        }

    private:
        // 客户端连接建立/断开回调处理
        void onConnection(const muduo::net::TcpConnectionPtr &conn)
        {
            if (conn->connected())
            {
                std::cout << "连接建立！\n";
                _downlatch.countDown(); // 计数器减一，唤醒connect阻塞函数
                _conn = ConnectionFactory::create(conn, _protocol);
            }
            else
            {
                std::cout << "连接断开!\n";
                _conn.reset();
            }
        }

        // 客户端收到数据回调，循环解析多条消息处理粘包
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp)
        {
            DLOG("连接有数据到来, 开始处理！");
            auto base_buf = BufferFactory::create(buf);
            while (1)
            {
                if (_protocol->canProcessed(base_buf) == false)
                {
                    // 缓冲区超限判定异常，主动断开连接
                    if (base_buf->readableSize() > maxDataSize)
                    {
                        conn->shutdown();
                        ELOG("缓冲区中数据过大！");
                        return;
                    }
                    // DLOG("数据量不足！");
                    break;
                }
                // DLOG("缓冲区中数据可处理！");
                BaseMessage::ptr msg;
                bool ret = _protocol->onMessage(base_buf, msg);
                // 报文解析格式错误，关闭异常连接
                if (ret == false)
                {
                    conn->shutdown();
                    ELOG("缓冲区中数据错误！");
                    return;
                }
                // DLOG("缓冲区中数据解析完毕，调用回调函数进行处理！");
                // 分发解析完成的消息到上层注册回调
                if (_cb_message)
                    _cb_message(_conn, msg);
            }
        }

    private:
        const size_t maxDataSize = (1 << 16);    // 单连接最大缓冲区 64KB
        BaseProtocol::ptr _protocol;             // 协议解析实例
        BaseConnection::ptr _conn;               // 当前客户端唯一连接对象
        muduo::CountDownLatch _downlatch;        // 同步工具：阻塞等待连接完成
        muduo::net::EventLoopThread _loopthread; // 客户端独立事件循环线程
        muduo::net::EventLoop *_baseloop;        // 事件循环指针
        muduo::net::TcpClient _client;            // muduo原生客户端对象
    };

    // 客户端工厂类，统一创建RPC客户端实例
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