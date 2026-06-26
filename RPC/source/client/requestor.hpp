#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <future>
#include <functional>

// =========================================================================
// requestor.hpp —— 客户端请求-响应匹配器（异步 RPC 的基础设施）
//
// 【在框架中的位置】
//
//   客户端各业务模块在「发请求并等待响应」时都依赖本类：
//
//     RpcCaller    → 同步/异步 RPC 调用
//     Provider     → 向注册中心注册服务
//     Discoverer   → 服务发现
//     TopicManager → create/subscribe/publish 等主题操作
//
//   上层模块负责构造具体请求消息（RpcRequest / ServiceRequest …），
//   Requestor 只负责：登记 rid → 发送 → 响应到达时按 rid 唤醒等待方。
//
// 【核心机制：rid 映射表】
//
//   发送前：newDescribe 以 req->rid() 为 key 存入 _request_desc
//   响应到：Dispatcher 收到 RSP_* → onResponse → 用 msg->rid() 查表
//   匹配后：set_value(promise) 或触发 callback，再 delDescribe
//
//   rid 由 UUID::uuid() 在业务层生成；服务端响应必须 setId(req->rid()) 原样带回。
//
// 【与 Dispatcher 的配合】（rpc_client.hpp 等）
//
//   registerHandler<BaseMessage>(RSP_RPC,    Requestor::onResponse)
//   registerHandler<BaseMessage>(RSP_SERVICE, Requestor::onResponse)
//   registerHandler<BaseMessage>(RSP_TOPIC,   Requestor::onResponse)
//
//   推送类消息（如 TOPIC_PUBLISH）不走 Requestor，由独立 Handler 处理。
//
// 【三种 send 模式】（对应 fields.hpp 的 RType）
//
//   send(conn, req, rsp)           同步：内部 future.get() 阻塞直到响应
//   send(conn, req, async_rsp)     异步：返回 future，调用方自行 get()
//   send(conn, req, callback)      回调：响应到达时调用 std::function
//
// 【典型调用链】（同步 RPC）
//
//   RpcCaller::call
//     → 构造 RpcRequest，setId(UUID::uuid())
//     → Requestor::send(conn, req, rsp_msg)   // 阻塞
//     → conn->send(req)                         // LV 协议发出
//     … 服务端处理 …
//     → Dispatcher → Requestor::onResponse
//     → promise.set_value(msg) → send() 中 get() 返回
// =========================================================================
namespace rpc
{
    namespace client
    {
        class Requestor
        {
        public:
            using ptr = std::shared_ptr<Requestor>;
            using RequestCallback = std::function<void(const BaseMessage::ptr &)>;
            using AsyncResponse = std::future<BaseMessage::ptr>;

            // 一次待完成的请求：原始请求 + 等待方式（promise 或 callback）
            struct RequestDescribe
            {
                using ptr = std::shared_ptr<RequestDescribe>;
                BaseMessage::ptr request;                // 原始请求消息（备查，匹配主要靠 rid）
                RType rtype;                             // 等待方式：REQ_ASYNC 或 REQ_CALLBACK
                std::promise<BaseMessage::ptr> response; // 同步/异步模式：响应到达时 set_value
                RequestCallback callback;                // 回调模式：响应到达时触发
            };

            // Dispatcher 注册的响应回调：按 rid 查找并完成对应的等待
            void onResponse(const BaseConnection::ptr &conn, BaseMessage::ptr &msg)
            {
                std::string rid = msg->rid();
                RequestDescribe::ptr rdp = getDescribe(rid);
                if (rdp.get() == nullptr)
                {
                    ELOG("收到响应 - %s, 但是未找到对应的请求描述！", rid.c_str());
                    return;
                }
                if (rdp->rtype == RType::REQ_ASYNC)
                {
                    rdp->response.set_value(msg);
                }
                else if (rdp->rtype == RType::REQ_CALLBACK)
                {
                    if (rdp->callback)
                        rdp->callback(msg);
                }
                else
                {
                    ELOG("请求类型未知！!");
                }
                delDescribe(rid);
            }

            // 异步模式：返回 future，不阻塞当前线程
            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, AsyncResponse &async_rsp)
            {
                RequestDescribe::ptr rdp = newDescribe(req, RType::REQ_ASYNC);
                if (rdp.get() == nullptr)
                {
                    ELOG("构造请求描述对象失败！");
                    return false;
                }
                conn->send(req);
                async_rsp = rdp->response.get_future();
                return true;
            }

            // 同步模式：阻塞直到 onResponse 中 set_value（RpcCaller / Provider 等常用）
            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, BaseMessage::ptr &rsp)
            {
                AsyncResponse rsp_future;
                bool ret = send(conn, req, rsp_future);
                if (ret == false)
                {
                    return false;
                }
                rsp = rsp_future.get();
                return true;
            }

            // 回调模式：响应到达时异步触发 callback（RpcCaller 异步 call 使用）
            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, const RequestCallback &cb)
            {
                RequestDescribe::ptr rdp = newDescribe(req, RType::REQ_CALLBACK, cb);
                if (rdp.get() == nullptr)
                {
                    ELOG("构造请求描述对象失败！");
                    return false;
                }
                conn->send(req);
                return true;
            }

        private:
            // 发送前登记：rid → RequestDescribe（调用方需已 setId）
            RequestDescribe::ptr newDescribe(const BaseMessage::ptr &req, RType rtype,
                                             const RequestCallback &cb = RequestCallback())
            {
                std::unique_lock<std::mutex> lock(_mutex);
                RequestDescribe::ptr rd = std::make_shared<RequestDescribe>();
                rd->request = req;
                rd->rtype = rtype;
                if (rtype == RType::REQ_CALLBACK && cb)
                {
                    rd->callback = cb;
                }
                _request_desc.insert(std::make_pair(req->rid(), rd));
                return rd;
            }

            RequestDescribe::ptr getDescribe(const std::string &rid)
            {
                // 根据响应中的 rid 查找尚未完成的请求描述
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _request_desc.find(rid);
                if (it == _request_desc.end())
                {
                    return RequestDescribe::ptr();
                }
                return it->second;
            }

            void delDescribe(const std::string &rid)
            {
                // 响应处理完毕后从映射表移除，避免 rid 重复使用造成误匹配
                std::unique_lock<std::mutex> lock(_mutex);
                _request_desc.erase(rid);
            }

        private:
            std::mutex _mutex;                                                   // 保护 _request_desc 的并发读写
            std::unordered_map<std::string, RequestDescribe::ptr> _request_desc; // rid → 待完成请求
        };
    }
}