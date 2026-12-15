#pragma once

#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "rpc/common/logger.hpp"
#include "rpc/protocol/message.hpp"
#include "rpc/transport/transport.hpp"

namespace rpc
{
    namespace client
    {
        class CallManager
        {
        public:
            using ptr = std::shared_ptr<CallManager>;
            using ResponseCallback = std::function<void(const BaseMessage::ptr &)>;
            using AsyncResponse = std::future<BaseMessage::ptr>;

            struct PendingCall
            {
                using ptr = std::shared_ptr<PendingCall>;
                BaseMessage::ptr request;
                RType rtype = RType::REQ_ASYNC;
                std::promise<BaseMessage::ptr> promise;
                ResponseCallback callback;
            };

            void onResponse(const BaseConnection::ptr &conn, BaseMessage::ptr &msg)
            {
                (void)conn;
                std::string rid = msg->rid();
                PendingCall::ptr call = takePending(rid);
                if (!call)
                {
                    ELOG("Received response for unknown rid: %s", rid.c_str());
                    return;
                }
                if (call->rtype == RType::REQ_ASYNC)
                {
                    call->promise.set_value(msg);
                }
                else if (call->rtype == RType::REQ_CALLBACK)
                {
                    if (call->callback)
                    {
                        call->callback(msg);
                    }
                }
                else
                {
                    ELOG("Unknown request type for rid: %s", rid.c_str());
                }
            }

            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, AsyncResponse &async_rsp)
            {
                if (!conn || !conn->connected())
                {
                    ELOG("Send failed: connection is not active!");
                    return false;
                }
                PendingCall::ptr call = addPending(req, RType::REQ_ASYNC);
                if (!call)
                {
                    ELOG("Failed to register pending call!");
                    return false;
                }
                async_rsp = call->promise.get_future();
                conn->send(req);
                return true;
            }

            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, BaseMessage::ptr &rsp)
            {
                AsyncResponse rsp_future;
                if (!send(conn, req, rsp_future))
                {
                    return false;
                }
                rsp = rsp_future.get();
                return (rsp != nullptr);
            }

            bool send(const BaseConnection::ptr &conn, const BaseMessage::ptr &req, const ResponseCallback &cb)
            {
                if (!conn || !conn->connected())
                {
                    ELOG("Send failed: connection is not active!");
                    return false;
                }
                PendingCall::ptr call = addPending(req, RType::REQ_CALLBACK, cb);
                if (!call)
                {
                    ELOG("Failed to register pending callback call!");
                    return false;
                }
                conn->send(req);
                return true;
            }

        private:
            PendingCall::ptr addPending(const BaseMessage::ptr &req, RType rtype,
                                        const ResponseCallback &cb = ResponseCallback())
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto call = std::make_shared<PendingCall>();
                call->request = req;
                call->rtype = rtype;
                if (rtype == RType::REQ_CALLBACK && cb)
                {
                    call->callback = cb;
                }
                _pending_calls[req->rid()] = call;
                return call;
            }

            PendingCall::ptr takePending(const std::string &rid)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _pending_calls.find(rid);
                if (it == _pending_calls.end())
                {
                    return PendingCall::ptr();
                }
                PendingCall::ptr call = it->second;
                _pending_calls.erase(it);
                return call;
            }

        private:
            std::mutex _mutex;
            std::unordered_map<std::string, PendingCall::ptr> _pending_calls;
        };
    } // namespace client
} // namespace rpc
