#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <unordered_map>
#include <unordered_set>

namespace rpc
{
    namespace server
    {
        // TopicManager —— 主题服务核心管理器
        // 实现发布订阅模型：主题创建/删除、订阅/取消订阅、消息广播推送
        // 维护两张双向映射表：
        //   _topics       : 主题名 → Topic对象（管理该主题所有订阅者）
        //   _subscribers  : 连接对象 → Subscriber对象（记录该客户端订阅的全部主题）
        // 收到 REQ_TOPIC 消息后根据 optype 分发处理，连接断开自动清理订阅关系
        class TopicManager
        {
        public:
            using ptr = std::shared_ptr<TopicManager>;
            TopicManager() {}

            // 主题消息统一分发入口，由Dispatcher注册为REQ_TOPIC类型回调
            // :conn 发起操作的客户端连接  :msg 解析完成的主题请求报文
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
                    // 未知操作类型，返回操作非法错误响应
                    return errorResponse(conn, msg, RCode::RCODE_INVALID_OPTYPE);
                }
                // 订阅/发布时主题不存在，返回找不到主题错误
                if (!ret)
                {
                    return errorResponse(conn, msg, RCode::RCODE_NOT_FOUND_TOPIC);
                }
                // 所有合法操作执行完毕，返回成功应答
                return topicResponse(conn, msg);
            }

            // 客户端连接断开回调，清理该连接所有订阅关系   :conn 断开的客户端连接
            // 发布者断连无需额外处理，订阅者断连需要从所有对应主题移除自身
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
                    // 收集该订阅者所有订阅过的主题
                    for (auto &topic_name : subscriber->topics)
                    {
                        auto topic_it = _topics.find(topic_name);
                        if (topic_it == _topics.end())
                            continue;
                        topics.push_back(topic_it->second);
                    }
                    // 全局订阅映射表移除该连接
                    _subscribers.erase(it);
                }
                // 逐个从主题内部订阅列表移除当前订阅者
                for (auto &topic : topics)
                {
                    topic->removeSubscriber(subscriber);
                }
            }

        private:
            // 构造并发送主题操作错误响应
            // :conn 客户端连接  msg 原始主题请求报文（复用rid）  rcode 错误状态码
            void errorResponse(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg, RCode rcode)
            {
                auto msg_rsp = MessageFactory::create<TopicResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_TOPIC);
                msg_rsp->setRCode(rcode);
                conn->send(msg_rsp);
            }

            // 主题操作成功统一应答，返回RCODE_OK
            // :conn 客户端连接  msg 原始主题请求报文（复用rid）
            void topicResponse(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                auto msg_rsp = MessageFactory::create<TopicResponse>();
                msg_rsp->setId(msg->rid());
                msg_rsp->setMType(MType::RSP_TOPIC);
                msg_rsp->setRCode(RCode::RCODE_OK);
                conn->send(msg_rsp);
            }

            // TOPIC_CREATE：创建全新主题对象存入全局主题表
            // :conn 客户端连接  msg 主题创建请求报文
            void topicCreate(const BaseConnection::ptr &conn, const TopicRequest::ptr &msg)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                std::string topic_name = msg->topicKey();
                auto topic = std::make_shared<Topic>(topic_name);
                _topics.insert(std::make_pair(topic_name, topic));
            }

            // TOPIC_REMOVE：删除指定主题，同步清理所有订阅该主题的记录
            // :conn 客户端连接   msg 主题删除请求报文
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
                    // 先取出全部订阅者，再删除主题
                    subscribers = it->second->subscribers;
                    _topics.erase(it);
                }
                // 通知每个订阅者，从自身订阅列表移除该已删除主题
                for (auto &subscriber : subscribers)
                {
                    subscriber->removeTopic(topic_name);
                }
            }

            // TOPIC_SUBSCRIBE：客户端订阅指定主题，建立双向绑定关系
            // :conn 客户端连接   msg 订阅请求报文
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
                    // 查找或新建当前连接对应的订阅者对象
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
                // 双向绑定：主题添加订阅者，订阅者记录订阅主题
                topic->appendSubscriber(subscriber);
                subscriber->appendTopic(msg->topicKey());
                return true;
            }

            // TOPIC_CANCEL：取消主题订阅，解除订阅者与主题双向关联
            // :conn 客户端连接  msg 取消订阅请求报文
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

            // TOPIC_PUBLISH：向指定主题所有订阅者广播消息
            // :conn 发布消息的客户端连接  :msg 发布消息请求报文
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
            // 订阅者结构体：绑定一条客户端连接，记录该连接订阅的所有主题
            struct Subscriber
            {
                using ptr = std::shared_ptr<Subscriber>;
                std::mutex _mutex;                      // 成员topics读写互斥锁
                BaseConnection::ptr conn;               // 对应客户端网络连接
                std::unordered_set<std::string> topics; // 当前已订阅主题集合

                Subscriber(const BaseConnection::ptr &c) : conn(c) {}

                // 线程安全新增一个订阅主题
                void appendTopic(const std::string &topic_name)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    topics.insert(topic_name);
                }

                // 线程安全移除一个订阅主题
                void removeTopic(const std::string &topic_name)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    topics.erase(topic_name);
                }
            };

            // 主题结构体：绑定主题名称，维护该主题全部订阅者集合
            // 支持新增/移除订阅者、向所有订阅者批量推送消息
            struct Topic
            {
                using ptr = std::shared_ptr<Topic>;
                std::mutex _mutex;                               // 订阅集合读写锁
                std::string topic_name;                          // 主题名称
                std::unordered_set<Subscriber::ptr> subscribers; // 当前该主题所有订阅者

                Topic(const std::string &name) : topic_name(name) {}

                // 线程安全添加订阅者
                void appendSubscriber(const Subscriber::ptr &subscriber)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    subscribers.insert(subscriber);
                }

                // 线程安全移除订阅者
                void removeSubscriber(const Subscriber::ptr &subscriber)
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    subscribers.erase(subscriber);
                }

                // 遍历所有订阅者，群发推送消息
                // : msg 待推送的TopicRequest报文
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
            std::mutex _mutex;                                                     // 顶层全局容器读写互斥锁
            std::unordered_map<std::string, Topic::ptr> _topics;                   // 主题名 → 主题对象映射
            std::unordered_map<BaseConnection::ptr, Subscriber::ptr> _subscribers; // 连接 → 订阅者对象映射
        };
    }
}