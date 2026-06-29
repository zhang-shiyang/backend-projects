#pragma once
#include "requestor.hpp"

namespace rpc
{
    namespace client
    {   
        // -------------------------------------------------------------------------
        // RpcCaller —— RPC调用封装器
        //
        // 基于底层Requestor实现三种风格的RPC远程调用：
        // 1. 同步阻塞调用：call(..., Json::Value &result)，阻塞等待应答返回结果
        // 2. Future异步调用：call(..., JsonAsyncResponse &result)，立刻返回future，后续get()阻塞取值
        // 3. 回调异步调用：call(..., JsonResponseCallback cb)，应答抵达自动执行用户回调
        //
        // 内部职责：组装RpcRequest请求报文、调用Requestor发送、应答消息类型转换、
        //           状态码校验、提取业务result结果，屏蔽底层网络与消息匹配细节
        // -------------------------------------------------------------------------
        class RpcCaller
        {
        public:
            using ptr = std::shared_ptr<RpcCaller>;

            // future异步调用返回类型，内部封装Json业务结果
            using JsonAsyncResponse = std::future<Json::Value>;
            // 用户自定义回调类型：收到正常业务结果后传入Json::Value执行
            using JsonResponseCallback = std::function<void(const Json::Value &)>;

            // 构造RPC调用器，依赖注入Requestor应答匹配管理器
            // :requestor 全局共享的请求应答匹配对象
            RpcCaller(const Requestor::ptr &requestor) : _requestor(requestor) {}

            // 同步阻塞式RPC调用
            // :conn 与RPC服务端的连接对象    method 要调用的远程方法名
            // :params 调用入参JSON对象      result 出参，服务端返回的业务结果JSON
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, Json::Value &result)
            {
                DLOG("开始同步rpc调用...");
                // 1. 构造RPC请求报文，填充唯一RID、消息类型、方法名、参数
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);
                BaseMessage::ptr rsp_msg;

                // 2. 交由Requestor发送并阻塞等待应答匹配
                bool ret = _requestor->send(conn, std::dynamic_pointer_cast<BaseMessage>(req_msg), rsp_msg);
                if (ret == false)
                {
                    ELOG("同步Rpc请求失败！");
                    return false;
                }
                DLOG("收到响应,进行解析,获取结果！");

                // 3. 基类消息向下转型为RPC响应对象
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(rsp_msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("rpc响应, 向下类型转换失败！");
                    return false;
                }
                // 4. 校验业务状态码，非OK则调用失败
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("rpc请求出错: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    return false;
                }
                // 5. 提取业务返回值
                result = rpc_rsp_msg->result();
                DLOG("结果设置完毕！");
                return true;
            }

            // Future模式异步RPC调用，调用线程不阻塞
            // :conn 与RPC服务端的连接对象  method 远程方法名
            // :params 调用入参JSON   result 出参future对象，后续可调用get()阻塞获取返回结果
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, JsonAsyncResponse &result)
            {
                // 构造RPC请求报文
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);

                // 创建promise用于应答回调时填充结果，绑定future对外返回
                auto json_promise = std::make_shared<std::promise<Json::Value>>();
                result = json_promise->get_future();
                // 绑定内部中转回调，交给Requestor回调模式处理应答
                Requestor::RequestCallback cb = std::bind(&RpcCaller::Callback, this, json_promise, std::placeholders::_1);
                bool ret = _requestor->send(conn, std::dynamic_pointer_cast<BaseMessage>(req_msg), cb);
                if (ret == false)
                {
                    ELOG("异步Rpc请求失败！");
                    return false;
                }
                return true;
            }

            // 回调式异步RPC调用，应答抵达自动执行用户回调函数
            // :conn 与RPC服务端的连接对象  method 远程方法名
            // :params 调用入参JSON        cb 用户自定义回调函数，收到正常结果后触发
            bool call(const BaseConnection::ptr &conn, const std::string &method, const Json::Value &params, const JsonResponseCallback &cb)
            {
                // 构造RPC请求报文
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UUID::uuid());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);

                // 绑定内部中转回调，适配Requestor回调签名，内部再调用用户传入回调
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
            // 回调模式内部中转函数：校验应答合法性后触发用户自定义回调
            // :cb 用户注册的业务回调   msg 收到的原始响应基类消息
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
                // 校验无误，将业务结果传入用户回调
                cb(rpc_rsp_msg->result());
            }

            // Future异步模式内部中转函数：校验应答后给promise赋值，唤醒阻塞的future.get()
            // :result 持有future的promise智能指针对象   msg 收到的原始响应基类消息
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
                // 填充结果，解除外部future阻塞
                result->set_value(rpc_rsp_msg->result());
            }

        private:
            Requestor::ptr _requestor; // 请求应答匹配管理器，由上层RpcClient注入共享实例
        };
    }
}