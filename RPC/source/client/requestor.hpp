#pragma once
#include "../common/net.hpp"
#include "../common/message.hpp"
#include <future>
#include <functional>

namespace rpc
{
    namespace client
    {   
        // -------------------------------------------------------------------------
        // Requestor —— 客户端请求应答匹配管理器
        //
        // 核心作用：依靠全局唯一 RID 实现「请求报文」与「响应报文」配对，
        // 同时提供三种调用模式：同步阻塞 / future异步 / 回调异步。
        //
        // 工作流程：
        // 1. 发起send时，以RID为key创建RequestDescribe存入映射表，登记等待方式
        // 2. 收到服务端响应后，onResponse根据RID查找请求记录，唤醒future或执行回调
        // 3. 处理完毕删除该RID记录，防止内存堆积与串号匹配问题
        // -------------------------------------------------------------------------
        class Requestor
        {
        public:
            using ptr = std::shared_ptr<Requestor>;
            // 响应回调类型：收到应答后传入完整响应消息
            using RequestCallback = std::function<void(const BaseMessage::ptr &)>;
            // 异步返回类型：std::future用于等待响应结果
            using AsyncResponse = std::future<BaseMessage::ptr>;

            // 单次未完成请求上下文描述结构体
            // 保存原始请求、等待模式、同步promise、异步回调，用于收到响应后匹配处理
            struct RequestDescribe
            {
                using ptr = std::shared_ptr<RequestDescribe>;
                BaseMessage::ptr request;                // 原始请求报文（留存备查，匹配核心依靠RID）
                RType rtype;                             // 请求等待模式：同步future / 回调模式
                std::promise<BaseMessage::ptr> response; // 同步/异步future模式：收到结果填充值唤醒等待线程
                RequestCallback callback;                // 回调模式：收到响应后执行自定义回调函数
            };

            // 分发器注册的响应统一处理入口，完成应答匹配与结果交付
            // :conn 收到响应的客户端连接  msg 服务端返回的响应消息
            void onResponse(const BaseConnection::ptr &conn, BaseMessage::ptr &msg)
            {
                std::string rid = msg->rid();
                RequestDescribe::ptr rdp = getDescribe(rid);
                if (rdp.get() == nullptr)
                {
                    ELOG("收到响应 - %s, 但是未找到对应的请求描述！", rid.c_str());
                    return;
                }
                // 根据请求类型分发处理逻辑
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
                // 匹配完成，删除请求记录
                delDescribe(rid);
            }

            // 异步Future模式发送请求，立即返回future不阻塞当前线程
            // :conn 客户端连接对象  req 待发送请求报文（必须已提前设置RID）  async_rsp 输出future对象，后续可get()阻塞获取响应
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

            // 同步阻塞模式发送请求，调用get()阻塞直到收到应答
            // :conn 客户端连接对象  req 待发送请求报文（必须已提前设置RID）  rsp 输出收到的响应报文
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

            // 回调异步模式发送请求，响应到达自动执行传入回调函数
            // :conn 客户端连接对象  req 待发送请求报文（必须已提前设置RID）  cb 响应到达后的回调处理函数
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
            // 创建请求上下文并插入全局映射表，完成请求预登记
            // :req 已分配RID的请求消息  rtype 请求等待模式  cb 回调模式对应的回调函数，默认空  return 新建请求描述对象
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

            // 根据RID查找未完成请求上下文
            //:rid 请求唯一编号  return 找到返回请求描述对象，未找到返回空智能指针
            RequestDescribe::ptr getDescribe(const std::string &rid)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                auto it = _request_desc.find(rid);
                if (it == _request_desc.end())
                {
                    return RequestDescribe::ptr();
                }
                return it->second;
            }

            // 应答处理完毕，移除RID对应的请求记录，防止内存泄漏与串号
            // :rid 请求唯一编号
            void delDescribe(const std::string &rid)
            {
                std::unique_lock<std::mutex> lock(_mutex);
                _request_desc.erase(rid);
            }

        private:
            std::mutex _mutex;          // 请求映射表多线程读写互斥锁                                        
            std::unordered_map<std::string, RequestDescribe::ptr> _request_desc; // RID → 正在等待应答的请求上下文
        };
    }
}