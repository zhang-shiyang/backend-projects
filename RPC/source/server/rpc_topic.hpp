#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <unordered_map>
#include <unordered_set>
// =========================================================================
        // server/rpc_topic.hpp —— 主题发布/订阅服务端（test3 核心）
        //
        // 【在框架中的位置】
        //
        //   client/rpc_topic.hpp  → 客户端 create/subscribe/publish
        //   server/rpc_topic.hpp  → 本文件：TopicManager 维护主题与订阅者
        //   server/rpc_server.hpp → TopicServer 持有 TopicManager，监听主题服务端口
        //
        // 【核心数据结构】
        //
        //   _topics      : topic_name → Topic（该主题有哪些 Subscriber）
        //   _subscribers : BaseConnection → Subscriber（该连接订阅了哪些 topic）
        //
        //   Topic      —— 一个主题 + 其订阅者集合
        //   Subscriber —— 一个客户端连接 + 其订阅的主题名集合
        //   双向关联：订阅时 topic.appendSubscriber + subscriber.appendTopic
        //
        // 【test3 典型流程】
        //
        //   1. publish_client → create("hello")     TOPIC_CREATE
        //   2. subscribe_client → create + subscribe TOPIC_SUBSCRIBE
        //   3. publish_client → publish("hello", msg) TOPIC_PUBLISH → 广播给所有 Subscriber
        //   4. subscribe_client 收到服务端 push 的 TopicRequest（optype=PUBLISH）
        //
        // 【Dispatcher 注册】（TopicServer）
        //   registerHandler<TopicRequest>(REQ_TOPIC, TopicManager::onTopicRequest)
        //
        // 【复盘注意】当前实现存在几处逻辑问题，阅读时需对照代码：
        //   · topicCreate 未向 _topics 插入主题，且自行 send 后 onTopicRequest 还会再 topicResponse
        //   · topicPulish 找到主题后未调用 pushMessage 广播（函数名拼写为 Pulish）
        //   · topicRemove 主题不存在时静默 return，外层仍会发成功响应
        // =========================================================================
namespace rpc
{
    namespace server
    {
        class TopicManager
        {
        public:
            using ptr = std::shared_ptr<TopicManager>;
            TopicManager() {}

            // Dispatcher 回调入口：按 TopicOptype 分发到各处理函数
            void onTopicRequest(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                TopicOptype topic_optype = msg->optype();
                bool ret = true;
                switch (topic_optype)
                {
                case TopicOptype::TOPIC_CREATE:
                    topicCreate(conn, msg);
                    break;
                case TopicOptype::TOPIC_REMOVE:
                    topicRemove(conn, msg);
                    break;
                case TopicOptype::TOPIC_SUBSCRIBE:
                    ret = topicSubscribe(conn, msg);
                    break;
                case TopicOptype::TOPIC_CANCEL:
                    topicCancel(conn, msg);
                    break;
                case TopicOptype::TOPIC_PUBLISH:
                    ret = topicPulish(conn, msg);
                    break;
                default:
                    return errorResponse(conn, msg, RCode::RCODE_INVALID_OPTYPE);
                }
                if (!ret)
                {
                    return errorResponse(conn, msg, RCode::RCODE_NOT_FOUND_TOPIC);
                }
                return topicResponse(conn, msg);
            }

            
            // TopicServer 连接断开回调：清理订阅者关联（发布者断连无需处理）
            void onShutdown(const BaseConnection::ptr &conn)
            {
                std::vector<Topic::ptr> topics;
                Subscriber::ptr subscriber;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _subscribers.find(conn);
                    if (it == _subscribers.end())
                    {
                        return;
                    }
                    subscriber = it->second;
                    for (auto &topic_name : subscriber->topics)
                    {
                        auto topic_it = _topics.find(topic_name);
                        if (topic_it == _topics.end())
                            continue;
                        topics.push_back(topic_it->second);
                    }
                    _subscribers.erase(it);
                }
                for (auto &topic : topics)
                {
                    topic->removeSubscriber(subscriber);
                }
            }

        private:
            void errorResponse(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg, RCode rcode)
            {
                auto msg_rsp = MessageFactory::create<TopicResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_TOPIC);
                msg_rsp->setRCode(rcode);
                conn->send(msg_rsp);
            }

            // 操作成功时的统一响应（仅 rcode=OK）
            void topicResponse(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<TopicResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_TOPIC);
                msg_rsp->setRCode(RCode::RCODE_OK);
                conn->send(msg_rsp);
            }
            
            // TOPIC_CREATE：在 _topics 中创建 Topic 对象
            void topicCreate(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                std::string topic_name = msg->topicKey();
                auto topic = std::make_shared<Topic>(topic_name);
                _topics.insert(std::make_pair(topic_name, topic));
            }

            // TOPIC_REMOVE：删除主题，并从各 Subscriber 中移除该主题名
            void topicRemove(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                std::string topic_name = msg->topicKey();
                std::unordered_set<Subscriber::ptr> subscribers;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _topics.find(topic_name);
                    if (it == _topics.end())
                    {
                        return;
                    }
                    subscribers = it->second->subscribers;
                    _topics.erase(it);
                }
                for (auto &subscriber : subscribers)
                {
                    subscriber->removeTopic(topic_name);
                }
            }

            // TOPIC_SUBSCRIBE：主题必须已存在；按连接查找或创建 Subscriber，建立双向关联
            bool topicSubscribe(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                Topic::ptr topic;
                Subscriber::ptr subscriber;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto topic_it = _topics.find(msg->topicKey());
                    if (topic_it == _topics.end())
                    {
                        return false;
                    }
                    topic = topic_it->second;
                    auto sub_it = _subscribers.find(conn);
                    if (sub_it != _subscribers.end())
                    {
                        subscriber = sub_it->second;
                    }
                    else
                    {
                        subscriber = std::make_shared<Subscriber>(conn);
                        _subscribers.insert(std::make_pair(conn, subscriber));
                    }
                }
                topic->appendSubscriber(subscriber);
                subscriber->appendTopic(msg->topicKey());
                return true;
            }

            // TOPIC_CANCEL：从主题和订阅者双方移除关联（主题/订阅者不存在时静默跳过）
            void topicCancel(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                Topic::ptr topic;
                Subscriber::ptr subscriber;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto topic_it = _topics.find(msg->topicKey());
                    if (topic_it != _topics.end())
                    {
                        topic = topic_it->second;
                    }
                    auto sub_it = _subscribers.find(conn);
                    if (sub_it != _subscribers.end())
                    {
                        subscriber = sub_it->second;
                    }
                }
                if (subscriber)
                    subscriber->removeTopic(msg->topicKey());
                if (topic && subscriber)
                    topic->removeSubscriber(subscriber);
            }

            // TOPIC_PUBLISH：向所有 Subscriber 推送消息（调用 pushMessage）
            bool topicPulish(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                Topic::ptr topic;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto topic_it = _topics.find(msg->topicKey());
                    if (topic_it == _topics.end())
                    {
                        return false;
                    }
                    topic = topic_it->second;
                }
                topic->pushMessage(msg);
                return true;
            }

        private:
            // 订阅者：一个连接 + 其订阅的主题名集合
            struct Subscriber
            {
                using ptr = std::shared_ptr<Subscriber>;
                std::mutex _mutex;
                BaseConnection::ptr conn;
                std::unordered_set<std::string> topics;

                Subscriber(const BaseConnection::ptr &c) : conn(c) {}

                void appendTopic(const std::string &topic_name)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    topics.insert(topic_name);
                }

                
                void removeTopic(const std::string &topic_name)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    topics.erase(topic_name);
                }
            };

            // 主题：主题名 + 订阅者集合； pushMessage 向所有订阅者 conn 发送同一条消息
            struct Topic
            {
                using ptr = std::shared_ptr<Topic>;
                std::mutex _mutex;
                std::string topic_name;
                std::unordered_set<Subscriber::ptr> subscribers;

                Topic(const std::string &name) : topic_name(name) {}

                void appendSubscriber(const Subscriber::ptr &subscriber)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    subscribers.insert(subscriber);
                }

                void removeSubscriber(const Subscriber::ptr &subscriber)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    subscribers.erase(subscriber);
                }

                // 广播：将发布消息（TopicRequest）推送给每个订阅者的连接
                void pushMessage(const BaseMessage::ptr &msg)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    for (auto &subscriber : subscribers)
                    {
                        subscriber->conn->send(msg);
                    }
                }
            };

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, Topic::ptr> _topics;
            std::unordered_map<BaseConnection::ptr, Subscriber::ptr> _subscribers;
        };
    }
}