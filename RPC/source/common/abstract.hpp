#pragma once
#include <memory>
#include <functional>
#include "fields.hpp"

namespace rpc
{
    // 消息基类，所有具体业务消息的父类
    // 封装请求ID、消息类型公共属性，定义序列化、反序列化、合法性校验纯虚接口
    class BaseMessage
    {
    public:
        using ptr = std::shared_ptr<BaseMessage>;

        // 虚析构，支持子类多态析构
        virtual ~BaseMessage() {}

        // 设置消息唯一请求ID    :id 字符串形式rid
        virtual void setId(const std::string &id)
        {
            _rid = id;
        }

        // 获取当前消息请求ID
        virtual std::string rid()
        {
            return _rid;
        }

        // 设置消息类型（MType枚举）
        virtual void setMType(MType mtype)
        {
            _mtype = mtype;
        }

        // 获取当前消息类型
        virtual MType mtype()
        {
            return _mtype;
        }

        // 纯虚函数：将当前消息对象序列化为字符串（JSON报文）
        virtual std::string serialize() = 0;

        // 纯虚函数：字符串反序列化填充当前消息成员
        virtual bool unserialize(const std::string &msg) = 0;

        // 纯虚函数：校验当前消息字段合法性
        virtual bool check() = 0;

    private:
        MType _mtype;     // 消息类型，对应MType枚举
        std::string _rid; // 全局唯一请求ID
    };

    // 缓冲区抽象基类，屏蔽底层网络库Buffer差异
    class BaseBuffer
    {
    public:
        using ptr = std::shared_ptr<BaseBuffer>;

        // 获取缓冲区当前可读总字节数
        virtual size_t readableSize() = 0;

        // 查看缓冲区头部4字节int32，不消费数据
        virtual int32_t peekInt32() = 0;

        // 丢弃缓冲区头部4字节int32，不读取返回值
        virtual void retrieveInt32() = 0;

        // 读取并消费缓冲区头部4字节int32
        virtual int32_t readInt32() = 0;

        // 读取指定长度字节并消费，转为字符串返回
        virtual std::string retrieveAsString(size_t len) = 0;
    };

    // 协议解析抽象基类，定义LV长度分包协议统一接口
    // 报文格式：| Len(4B) | mtype(4B) | idlen(4B) | rid | body(JSON) |
    class BaseProtocol
    {
    public:
        using ptr = std::shared_ptr<BaseProtocol>;

        // 判断缓冲区是否存在一条完整消息（处理粘包半包）   :buf 缓冲区对象
        virtual bool canProcessed(const BaseBuffer::ptr &buf) = 0;

        // 从缓冲区取出一条完整消息，解析生成BaseMessage对象
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) = 0;

        // 将消息对象打包为符合LV协议的二进制发送字符串
        virtual std::string serialize(const BaseMessage::ptr &msg) = 0;
    };

    // 连接抽象基类，屏蔽底层muduo连接细节
    // 提供统一发送、关闭、连接状态判断接口
    class BaseConnection
    {
    public:
        using ptr = std::shared_ptr<BaseConnection>;

        // 发送一条消息，内部完成协议打包发送
        virtual void send(const BaseMessage::ptr &msg) = 0;

        // 半关闭当前TCP连接
        virtual void shutdown() = 0;

        //  判断连接是否处于正常存活状态
        virtual bool connected() = 0;
    };

    // 连接建立回调：新连接接入时触发
    using ConnectionCallback = std::function<void(const BaseConnection::ptr &)>;
    // 连接关闭回调：连接断开时触发
    using CloseCallback = std::function<void(const BaseConnection::ptr &)>;
    // 消息到达回调：收到完整消息解析完成后触发
    using MessageCallback = std::function<void(const BaseConnection::ptr &, BaseMessage::ptr &)>;

    // RPC服务端抽象基类，定义服务端基础能力
    // 支持注册连接、关闭、消息三类回调，提供启动接口
    class BaseServer
    {
    public:
        using ptr = std::shared_ptr<BaseServer>;

        // 设置连接建立回调
        virtual void setConnectionCallback(const ConnectionCallback &cb)
        {
            _cb_connection = cb;
        }

        // 设置连接关闭回调
        virtual void setCloseCallback(const CloseCallback &cb)
        {
            _cb_close = cb;
        }

        // 设置消息到达处理回调
        virtual void setMessageCallback(const MessageCallback &cb)
        {
            _cb_message = cb;
        }

        // 纯虚启动函数：启动监听、事件循环，阻塞运行
        virtual void start() = 0;

    protected:
        ConnectionCallback _cb_connection; // 新连接回调
        CloseCallback _cb_close;           // 连接断开回调
        MessageCallback _cb_message;       // 消息处理回调
    };

    // RPC客户端抽象基类，定义客户端基础能力
    // 可注册回调、发起连接、收发消息、获取连接对象
    class BaseClient
    {
    public:
        using ptr = std::shared_ptr<BaseClient>;

        // 注册连接建立回调
        virtual void setConnectionCallback(const ConnectionCallback &cb)
        {
            _cb_connection = cb;
        }

        // 注册连接关闭回调
        virtual void setCloseCallback(const CloseCallback &cb)
        {
            _cb_close = cb;
        }

        // 注册消息接收回调
        virtual void setMessageCallback(const MessageCallback &cb)
        {
            _cb_message = cb;
        }

        // 发起连接到服务端，阻塞等待连接完成
        virtual void connect() = 0;

        // 主动断开与服务端连接
        virtual void shutdown() = 0;

        // 发送消息给服务端
        virtual bool send(const BaseMessage::ptr &) = 0;

        // 获取当前客户端所持连接对象，供请求管理器使用
        virtual BaseConnection::ptr connection() = 0;

        // 查询当前是否处于已连接状态
        virtual bool connected() = 0;

    protected:
        ConnectionCallback _cb_connection; // 连接建立回调
        CloseCallback _cb_close;           // 连接断开回调
        MessageCallback _cb_message;       // 消息接收回调
    };
}