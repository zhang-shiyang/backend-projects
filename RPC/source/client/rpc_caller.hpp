#pragma once
#include "requestor.hpp"

namespace rpc
{
    namespace client
    {
        // =========================================================================
        // rpc_caller.hpp —— RPC 客户端调用器（test1 / test2 客户端核心）
        //
        // 【在框架中的位置】
        //
        //   requestor.hpp   → 底层：rid 匹配 + 同步/回调发送
        //   rpc_caller.hpp  → 本文件：构造 RpcRequest、解析 RpcResponse::result
        //   rpc_client.hpp  → RpcClient 持有 RpcCaller，对外暴露 call(method, params)
        //
        // 【职责分工】
        //
        //   Requestor  只处理 BaseMessage 级别的请求-响应配对
        //   RpcCaller  在此基础上封装 RPC 语义：
        //     · 填充 method / parameters
        //     · 检查 rcode == RCODE_OK
        //     · 提取 result（Json::Value）返回给业务层
        //
        // 【三种 call 重载】
        //
        //   call(conn, method, params, result)         同步，阻塞直到拿到 result
        //   call(conn, method, params, future)         异步 future，自行 future.get()
        //   call(conn, method, params, callback)      回调，响应到达时触发
        //
        // 【典型调用链】（同步，test1）
        //
        //   RpcClient::call("Add", params, result)
        //     → RpcCaller::call(conn, "Add", params, result)
        //     → 构造 RpcRequest + UUID::uuid()
        //     → Requestor::send(conn, req, rsp)  阻塞
        //     → 服务端 RpcRouter 处理 → RpcResponse
        //     → Requestor::onResponse → result = rpc_rsp->result()
        // =========================================================================
        class RpcCaller
        {
        public:
            using ptr = std::shared_ptr<RpcCaller>;
            using JsonAsyncResponse = std::future<Json::Value>; // 异步模式返回的 future
            using JsonResponseCallback = std::function<void(const Json::Value &)>; // 回调模式的用户函数

            RpcCaller(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 同步 RPC 调用：阻塞直到收到响应，result 输出业务返回值
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, Json::Value &result)
            {
                DLOG("开始同步rpc调用...");
                // 1. 组织请求
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);
                BaseMessage::ptr rsp_msg;
                // 2. 发送请求
                bool ret = _requestor->send(conn, std::dynamic_pointer_cast<BaseMessage>(req_msg), rsp_msg);
                if (ret == false)
                {
                    ELOG("同步Rpc请求失败！");
                    return false;
                }
                DLOG("收到响应,进行解析,获取结果！");
                // 3. 等待响应
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(rsp_msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("rpc响应, 向下类型转换失败！");
                    return false;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("rpc请求出错: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    return false;
                }
                result = rpc_rsp_msg->result();
                DLOG("结果设置完毕！");
                return true;
            }

            // 异步 RPC 调用：立即返回 future，响应到达后 future 就绪
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, JsonAsyncResponse &result)
            {
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);

                auto json_promise = std::make_shared<std::promise<Json::Value>>();
                result = json_promise->get_future();
                Requestor::RequestCallback cb = std::bind(&RpcCaller::Callback, this, json_promise, std::placeholders::_1);
                bool ret = _requestor->send(conn, std::dynamic_pointer_cast<BaseMessage>(req_msg), cb);
                if (ret == false)
                {
                    ELOG("异步Roc请求失败！");
                    return false;
                }
                return true;
            }

            // 回调 RPC 调用：响应到达时调用用户传入的 JsonResponseCallback
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, const JsonResponseCallback &cb)
            {
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);

                Requestor::RequestCallback req_cb = std::bind(&RpcCaller::Callback1, this, cb, std::placeholders::_1);
                bool ret = _requestor->send(conn, std::dynamic_pointer_cast<BaseMessage>(req_msg), req_cb);
                if (ret == false)
                {
                    ELOG("回调Rpc请求失败！");
                    return false;
                }
                return true;
            }

        private:
            // Requestor 回调模式的中转：校验 rcode 后调用用户的 JsonResponseCallback
            void Callback1(const JsonResponseCallback &cb, const BaseMessage::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("rpc响应,向下类型转换失败！");
                    return;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("rpc回调请求出错: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    return;
                }
                cb(rpc_rsp_msg->result());
            }

            // Requestor 回调模式的中转：校验 rcode 后向 promise 写入 result（供 future.get()）
            void Callback(std::shared_ptr<std::promise<Json::Value>> result, const BaseMessage::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("rpc响应,向下类型转换失败！");
                    return;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("rpc异步请求出错: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    return;
                }
                result->set_value(rpc_rsp_msg->result());
            }

        private:
            Requestor::ptr _requestor; // 请求-响应匹配与发送（由 RpcClient 注入共享实例）
        };
    }
}