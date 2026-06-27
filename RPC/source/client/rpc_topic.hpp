#pragma once
#include "requestor.hpp"
#include <unordered_set>

namespace rpc
{
    namespace client
    {   

        // =========================================================================
        // client/rpc_topic.hpp —— 主题发布/订阅客户端（test3 核心）
        //
        // 【在框架中的位置】
        //
        //   server/rpc_topic.hpp  → 服务端 TopicManager：维护主题与订阅者、广播推送
        //   client/rpc_topic.hpp  → 本文件：客户端 TopicManager
        //   client/rpc_client.hpp → TopicClient 封装连接、Dispatcher 与对外 API
        //
        // 【职责分工】
        //
        //   Requestor     → 操作类请求（create/subscribe/publish）的同步请求-响应
        //   TopicManager  → 封装 TopicRequest 构造 + TopicResponse 校验
        //                   + 本地维护 SubCallback（接收服务端推送）
        //
        // 【两类消息方向】
        //
        //   客户端 → 服务端（同步，走 Requestor）：
        //     create / remove / subscribe / cancel / publish
        //     请求 MType::REQ_TOPIC，响应 MType::RSP_TOPIC
        //
        //   服务端 → 客户端（异步推送，不走 Requestor）：
        //     服务端 publish 后向订阅者 push TopicRequest（optype=TOPIC_PUBLISH）
        //     客户端 Dispatcher 以 REQ_TOPIC 注册 → onPublish → SubCallback
        //
        // 【TopicClient 的 Dispatcher 注册】
        //   RSP_TOPIC  → Requestor::onResponse（操作请求的同步响应）
        //   REQ_TOPIC  → TopicManager::onPublish（服务端推送的发布消息）
        //
        // 【test3 典型用法】
        //   subscribe_client: TopicClient → create("hello") → subscribe("hello", callback)
        //   publish_client:   TopicClient → create("hello") → publish("hello", "msg")
        // =========================================================================

        class TopicManager
        {
        public:
            using SubCallback = std::function<void(const std::string &key, const std::string &msg)>;
            using ptr = std::shared_ptr<TopicManager>;

            TopicManager(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 创建主题（TOPIC_CREATE）
            bool create(const BaseConnection::ptr &conn, const std::string &key)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_CREATE);
            }

            // 删除主题（TOPIC_REMOVE）
            bool remove(const BaseConnection::ptr &conn, const std::string &key)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_REMOVE);
            }   

            // 订阅主题：先本地注册 SubCallback，再发 TOPIC_SUBSCRIBE；失败则回滚回调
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

            // 取消订阅：先移除本地回调，再发 TOPIC_CANCEL
            bool cancel(const BaseConnection::ptr &conn, const std::string &key)
            {
                delSubscribe(key);
                return commonRequest(conn, key, TopicOptype::TOPIC_CANCEL);
            }

            // 向主题发布消息（TOPIC_PUBLISH，topic_msg 写入请求体）
            bool publish(const BaseConnection::ptr &conn, const std::string &key, const std::string &msg)
            {
                return commonRequest(conn, key, TopicOptype::TOPIC_PUBLISH, msg);
            }

            // 服务端推送入口：收到 REQ_TOPIC + TOPIC_PUBLISH 时，按主题名触发 SubCallback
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
            // 订阅前在本地注册推送回调（key → SubCallback）
            void addSubscribe(const std::string &key, const SubCallback &cb)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.insert(std::make_pair(key, cb));
            }

            // 取消订阅或 subscribe 失败回滚时移除本地回调
            void delSubscribe(const std::string &key)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _topic_callbacks.erase(key);
            }

            // 按主题名查找已注册的 SubCallback；未找到返回空 callback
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

            // 统一构造 TopicRequest → Requestor 同步等待 → 校验 TopicResponse::rcode
            bool commonRequest(const BaseConnection::ptr &conn, const std::string &key, TopicOptype type, const std::string &msg = "")
            {
                // 1. 构造请求对象，并填充数据
                auto msg_req = MessageFactory::create<TopicRequest>();
                msg_req->setId(UUID::uuid());
                msg_req->setMType(MType::REQ_TOPIC);
                msg_req->setOptype(type);
                msg_req->setTopicKey(key);
                if (type == TopicOptype::TOPIC_PUBLISH)
                {
                    msg_req->setTopicMsg(msg);
                }
                // 2. 向服务端发送请求，等待响应
                BaseMessage::ptr msg_rsp;
                bool ret = _requestor->send(conn, msg_req, msg_rsp);
                if (ret == false)
                {
                    ELOG("主题操作请求失败！");
                    return false;
                }
                // 3. 判断请求处理是否成功
                auto topic_rsp_msg = std::dynamic_pointer_cast<TopicResponse>(msg_rsp);
                if (!topic_rsp_msg)
                {
                    ELOG("主题操作响应, 向下类型转换失败！");
                    return false;
                }
                if (topic_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("主题操作请求出错: %s", errReason(topic_rsp_msg->rcode()).c_str());
                    return false;
                }
                return true;
            }

        private:
            std::mutex _mutex;  // 保护 _topic_callbacks 的并发访问
            std::unordered_map<std::string, SubCallback> _topic_callbacks; // 主题名 → 推送回调（onPublish 使用）
            Requestor::ptr _requestor; // 操作类请求的同步发送与响应匹配
        };
    }
}