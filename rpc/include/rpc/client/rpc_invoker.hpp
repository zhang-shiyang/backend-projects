#pragma once

#include <functional>
#include <future>
#include <memory>
#include <string>

#include "rpc/client/call_manager.hpp"
#include "rpc/common/logger.hpp"
#include "rpc/common/utils.hpp"
#include "rpc/protocol/message.hpp"

namespace rpc
{
    namespace client
    {
        class RpcInvoker
        {
        public:
            using ptr = std::shared_ptr<RpcInvoker>;
            using JsonAsyncResponse = std::future<Json::Value>;
            using JsonResponseCallback = std::function<void(const Json::Value &)>;

            explicit RpcInvoker(const CallManager::ptr &call_manager) : _call_manager(call_manager) {}

            bool call(const BaseConnection::ptr &conn, const std::string &method,
                      const Json::Value &params, Json::Value &result)
            {
                auto req_msg = buildRequest(method, params);
                BaseMessage::ptr rsp_msg;
                if (!_call_manager->send(conn, req_msg, rsp_msg))
                {
                    ELOG("Sync RPC call failed: %s", method.c_str());
                    return false;
                }
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(rsp_msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("Failed to cast response to RpcResponse!");
                    return false;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("RPC call '%s' error: %s", method.c_str(), errReason(rpc_rsp_msg->rcode()).c_str());
                    return false;
                }
                result = rpc_rsp_msg->result();
                return true;
            }

            bool call(const BaseConnection::ptr &conn, const std::string &method,
                      const Json::Value &params, JsonAsyncResponse &result)
            {
                auto req_msg = buildRequest(method, params);
                auto json_promise = std::make_shared<std::promise<Json::Value>>();
                result = json_promise->get_future();
                CallManager::ResponseCallback cb = std::bind(
                    &RpcInvoker::onAsyncResponse, this, json_promise, std::placeholders::_1);
                if (!_call_manager->send(conn, req_msg, cb))
                {
                    ELOG("Async RPC call failed: %s", method.c_str());
                    return false;
                }
                return true;
            }

            bool call(const BaseConnection::ptr &conn, const std::string &method,
                      const Json::Value &params, const JsonResponseCallback &cb)
            {
                auto req_msg = buildRequest(method, params);
                CallManager::ResponseCallback req_cb = std::bind(
                    &RpcInvoker::onCallbackResponse, this, cb, std::placeholders::_1);
                if (!_call_manager->send(conn, req_msg, req_cb))
                {
                    ELOG("Callback RPC call failed: %s", method.c_str());
                    return false;
                }
                return true;
            }

        private:
            static BaseMessage::ptr buildRequest(const std::string &method, const Json::Value &params)
            {
                auto req_msg = MessageFactory::create<RpcRequest>();
                req_msg->setId(UuidGenerator::next());
                req_msg->setMType(MType::REQ_RPC);
                req_msg->setMethod(method);
                req_msg->setParams(params);
                return req_msg;
            }

            void onCallbackResponse(const JsonResponseCallback &cb, const BaseMessage::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("Failed to cast callback response to RpcResponse!");
                    return;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("Callback RPC error: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    return;
                }
                if (cb)
                {
                    cb(rpc_rsp_msg->result());
                }
            }

            void onAsyncResponse(std::shared_ptr<std::promise<Json::Value>> promise,
                                 const BaseMessage::ptr &msg)
            {
                auto rpc_rsp_msg = std::dynamic_pointer_cast<RpcResponse>(msg);
                if (!rpc_rsp_msg)
                {
                    ELOG("Failed to cast async response to RpcResponse!");
                    promise->set_value(Json::Value());
                    return;
                }
                if (rpc_rsp_msg->rcode() != RCode::RCODE_OK)
                {
                    ELOG("Async RPC error: %s", errReason(rpc_rsp_msg->rcode()).c_str());
                    promise->set_value(Json::Value());
                    return;
                }
                promise->set_value(rpc_rsp_msg->result());
            }

        private:
            CallManager::ptr _call_manager;
        };
    } // namespace client
} // namespace rpc
