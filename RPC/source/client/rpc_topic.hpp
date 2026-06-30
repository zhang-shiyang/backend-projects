#pragma once
#include "requestor.hpp"
#include <unordered_set>

namespace rpc
{
    namespace client
    {
        // -------------------------------------------------------------------------
        // TopicManager —— 客户端发布订阅管理器
        //
        // 封装主题全部操作：创建/删除/订阅/取消订阅/发布消息
        // 内部维护本地主题-回调映射，订阅成功后，服务端推送的TOPIC_PUBLISH消息
        // 由onPublish入口分发到对应注册的用户回调，实现消息接收处理
        //
        // 核心流程：
        // 1. subscribe：先注册本地回调 → 发送订阅请求；请求失败则删除回调回滚
        // 2. cancel：先删除本地回调 → 发送取消订阅请求
        // 3. publish/create/remove：直接调用通用请求函数收发应答
        // 4. onPublish：被动接收服务端推送消息，匹配本地回调执行业务逻辑
        // -------------------------------------------------------------------------
        class TopicManager
        {
        public:
            using ptr = std::shared_ptr<TopicManager>;

            // 主题消息推送回调：入参(主题名, 消息内容)
            using SubCallback = std::function<void(const std::string &key, const std::string &msg)>;

            // 构造主题管理器，依赖Requestor完成请求发送与应答匹配
            TopicManager(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 向主题服务端发起创建主题请求
            // :conn 与TopicServer的连接对象   key 目标主题名称
            bool create(const BaseConnection::ptr &conn, const std::string &key)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_CREATE);
            }

            // 向主题服务端发起删除主题请求
            // :conn 与TopicServer的连接对象  key 待删除主题名称
            bool remove(const BaseConnection::ptr &conn, const std::string &key)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_REMOVE);
            }

            // 订阅指定主题，注册本地消息回调
            // 容错逻辑：先注册本地回调，网络请求失败则自动删除回调回滚状态
            // :conn 与TopicServer的连接对象  key 待订阅主题名  cb 收到该主题推送消息时触发的回调函数
            bool subscribe(const BaseConnection::ptr &conn, const std::string &key, const SubCallback &cb)
            {
                addSubscribe(key, cb);
                bool ret = commonRequest(conn, key, TopicOptype::TOPIC_SUBSCRIBE);
                if (ret == false)
                {
                    delSubscribe(key);
                    return false;
                }
                return true;
            }

            // 取消主题订阅，移除本地回调并通知服务端
            // :conn 与TopicServer的连接对象  key 待取消订阅的主题名
            bool cancel(const BaseConnection::ptr &conn, const std::string &key)
            {
                delSubscribe(key);
                return commonRequest(conn, key, TopicOptype::TOPIC_CANCEL);
            }

            // 向指定主题发布消息，由服务端广播给所有订阅客户端】
            // :conn 与TopicServer的连接对象  key 目标主题名   msg 待发送消息内容
            bool publish(const BaseConnection::ptr &conn, const std::string &key, const std::string &msg)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_PUBLISH, msg);
            }

            // 分发器注册的被动推送消息入口
            // 接收服务端主动下发的TOPIC_PUBLISH推送报文，匹配本地注册回调执行
            // :conn 收到推送的连接  msg 主题推送请求报文
            void onPublish(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                auto type = msg->optype();
                if (type != TopicOptype::TOPIC_PUBLISH)
                {
                    ELOG("收到了错误类型的主题操作！");
                    return;
                }
                std::string topic_key = msg->topicKey();
                std::string topic_msg = msg->topicMsg();
                auto callback = getSubscribe(topic_key);
                if (!callback)
                {
                    ELOG("收到了 %s 主题消息, 但是该消息无主题处理回调! ", topic_key.c_str());
                    return;
                }
                return callback(topic_key, topic_msg);
            }

        private:
            // 线程安全：新增主题-回调映射，订阅前置注册
            // :key 主题名  cb 消息接收回调
            void addSubscribe(const std::string &key, const SubCallback &cb)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.insert(std::make_pair(key, cb));
            }

            // 线程安全：删除指定主题对应的本地回调
            // 用于取消订阅、订阅失败回滚清理
            // :key 主题名
            void delSubscribe(const std::string &key)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.erase(key);
            }

            // 线程安全：查询主题对应的消息回调
            // :key 主题名
            const SubCallback getSubscribe(const std::string &key)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _topic_callbacks.find(key);
                if (it == _topic_callbacks.end())
                {
                    return SubCallback();
                }
                return it->second;
            }

            // 主题操作通用请求封装
            // 统一完成报文构造、同步发送、应答类型转换、状态码校验逻辑
            // :conn 主题服务连接   key 操作目标主题名  type 主题操作类型  msg 发布操作附带消息体
            bool commonRequest(const BaseConnection::ptr &conn, const std::string &key, TopicOptype type,
                               const std::string &msg = "")
            {
                // 1. 构造主题请求对象，填充基础字段
                auto msg_req = MessageFactory::create<TopicRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_TOPIC);
                msg_req->setOptype(type);
                msg_req->setTopicKey(key);
                // 发布类型单独填充消息内容
                if (type == TopicOptype::TOPIC_PUBLISH)
                {
                    msg_req->setTopicMsg(msg);
                }
                // 2. 借助Requestor同步发送并阻塞等待应答匹配
                BaseMessage::ptr msg_rsp;
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    ELOG("主题操作请求失败！");
                    return false;
                }
                // 3. 应答消息向下类型转换校验
                auto topic_rsp_msg = std::dynamic_pointer_cast<TopicResponse>(msg_rsp);
                if (!topic_rsp_msg)
                {
                    ELOG("主题操作响应, 向下类型转换失败！");
                    return false;
                }
                // 4. 校验业务返回码
                if (topic_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("主题操作请求出错: %s", errReason(topic_rsp_msg->rcode()).c_str());
                    return false;
                }
                return true;
            }

        private:
            std::mutex _mutex;                                             // 保护回调映射表并发读写
            std::unordered_map<std::string, SubCallback> _topic_callbacks; // 主题名 → 消息接收回调映射
            Requestor::ptr _requestor;                                     // 负责主题操作请求发送、应答RID匹配
        };
    }
}