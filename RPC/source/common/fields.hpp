// =========================================================================
    // fields.hpp —— 协议字典层（字段名 + 公共枚举）
    //
    // 【在框架中的位置】
    //
    //   fields.hpp   → 本文件：整个框架的「协议词汇表」，无外部依赖
    //   detail.hpp   → 日志 / JSON / UUID 工具（不依赖本文件）
    //   abstract.hpp → BaseMessage 使用 MType
    //   message.hpp  → 用 KEY_* 读写 JSON，用各枚举做 check() 校验
    //   net.hpp      → LV 协议头部读写 MType
    //   dispatcher.hpp → 以 MType 为 key 注册 Handler
    //   各业务模块   → 用 TopicOptype / ServiceOptype / RCode 驱动分支逻辑
    //
    // 【设计原则】
    //   本文件是 common 模块中依赖链最顶端的一层之一，只定义「协议约定」：
    //     1. JSON Body 中的字段名（KEY_* 宏）—— 避免魔法字符串散落各处
    //     2. 跨模块共用的枚举类型 —— 消息类型、错误码、操作类型、请求模式
    //   不涉及网络 IO、不涉及类实现、不包含业务处理逻辑。
    //
    // 【两类协议数据的分工】
    //
    //   数据位置              由谁定义              典型内容
    //   ─────────────────────────────────────────────────────────────
    //   LV 协议头部（二进制）  abstract.hpp + net.hpp  rid、mtype（MType）
    //   LV 协议 Body（JSON）   本文件 KEY_* + message.hpp  method、rcode 等
    //
    // 【枚举在框架中的三条主线】
    //
    //   MType        → 「这是什么消息」→ MessageFactory 创建对象 + Dispatcher 路由
    //   RCode        → 「处理成功还是失败」→ 所有 Response 的 rcode 字段
    //   *Optype      → 「具体做什么操作」→ Topic/Service 请求内的 optype 字段
    //   RType        → 「客户端怎么等响应」→ Requestor 内部，不出现在报文中
    // =========================================================================

#pragma once
#include <string>
#include <unordered_map>

namespace rpc
{
// -------------------------------------------------------------------------
    // JSON 字段名宏（KEY_*）
    //
    // 消息 Body 序列化为 JSON 对象后，以下宏即 JSON 中的 key 名称。
    // 读写统一通过 message.hpp 各消息类的 getter/setter，不直接拼字符串。
    //
    // 各字段在消息类型中的出现情况：
    //
    //   KEY_*          RpcRequest  RpcResponse  TopicRequest  TopicResponse
    //                  ServiceRequest            ServiceResponse
    //   ──────────────────────────────────────────────────────────────────
    //   method           ✓                        ✓              ✓(发现响应)
    //   parameters       ✓
    //   topic_key                                 ✓
    //   topic_msg                                 ✓(发布时)
    //   optype                                    ✓              ✓
    //   host             ✓(对象)                   ✓(数组,发现响应)
    //   rcode                        ✓            ✓              ✓
    //   result                       ✓
    // -------------------------------------------------------------------------

    #define KEY_METHOD "method"       // RPC/服务：方法名（如 "Add"），RpcRouter 据此查找回调
    #define KEY_PARAMS "parameters"   // RPC 请求：参数字段（Json 对象，键名需与服务端方法签名一致）
    #define KEY_TOPIC_KEY "topic_key" // 主题：主题名称（如 "news"）
    #define KEY_TOPIC_MSG "topic_msg" // 主题：发布的消息内容（字符串，仅 TOPIC_PUBLISH 时必填）
    #define KEY_OPTYPE "optype"       // 主题/服务：操作类型（整型，对应 TopicOptype / ServiceOptype）
    #define KEY_HOST "host"           // 服务：主机地址（请求中为单个对象，发现响应中为数组）
    #define KEY_HOST_IP "ip"          // host 子字段：Provider 的 IP 地址
    #define KEY_HOST_PORT "port"      // host 子字段：Provider 的端口号
    #define KEY_RCODE "rcode"         // 响应：结果状态码（整型，对应 RCode 枚举，0 = 成功）
    #define KEY_RESULT "result"       // RPC 响应：业务返回值（Json 任意类型）

    // -------------------------------------------------------------------------
    // MType —— 消息类型（Message Type）
    //
    // 标识「这是一条什么业务的消息」，是框架路由的核心依据，贯穿三层：
    //
    //   1. LV 协议头部（net.hpp LVProtocol）
    //      serialize 时写入，onMessage 时读出（4 字节整型，网络字节序）
    //
    //   2. MessageFactory（message.hpp）
    //      create(mtype) 创建对应的 C++ 消息对象（RpcRequest / TopicResponse 等）
    //
    //   3. Dispatcher（dispatcher.hpp）
    //      registerHandler<T>(mtype, handler) 注册路由表
    //      onMessage 时按 msg->mtype() 查找并调用 Handler
    //
    // 命名规则：REQ_* = 请求，RSP_* = 响应；中间单词表示业务域
    //
    // 完整映射表：
    //   MType           C++ 类            典型注册方（服务端/客户端）
    //   ────────────────────────────────────────────────────────────────
    //   REQ_RPC         RpcRequest        RpcServer 注册 RPC Handler
    //   RSP_RPC         RpcResponse       RpcClient 注册响应回调（Requestor）
    //   REQ_TOPIC       TopicRequest      TopicServer 处理；TopicClient 收推送
    //   RSP_TOPIC       TopicResponse     TopicClient 注册操作结果回调
    //   REQ_SERVICE     ServiceRequest    RegistryServer；Discoverer 收上下线通知
    //   RSP_SERVICE     ServiceResponse   Provider/Discoverer 注册响应回调
    // -------------------------------------------------------------------------
    enum class MType
    {
        REQ_RPC = 0,    // RPC 调用请求（RpcRequest）
        RSP_RPC,        // RPC 调用响应（RpcResponse）
        REQ_TOPIC,      // 主题操作请求；服务端 pushMessage 推送给订阅者也用此类型
        RSP_TOPIC,      // 主题操作响应（TopicResponse）
        REQ_SERVICE,    // 服务注册/发现/上下线通知（ServiceRequest）
        RSP_SERVICE     // 服务注册/发现响应（ServiceResponse）
    };

    // -------------------------------------------------------------------------
    // RCode —— 响应状态码（Result Code）
    //
    // 所有 *Response 消息 Body 中的 rcode 字段取值。
    // 客户端标准处理流程：
    //   1. 收到响应 → dynamic_pointer_cast 到具体 Response 类型
    //   2. 判断 rcode() == RCode::RCODE_OK
    //   3. 成功则读取 result / hosts 等业务字段；失败则 ELOG(errReason(rcode))
    //
    // 各状态码的产生方（便于复盘时定位错误来源）：
    //   RCODE_OK              —— 各模块正常处理完毕
    //   RCODE_PARSE_FAILED    —— 预留（网络层解析失败目前直接 ELOG，未写入响应）
    //   RCODE_ERROR_MSGTYPE   —— 预留
    //   RCODE_INVALID_MSG     —— 预留（message::check() 失败目前未统一回写）
    //   RCODE_DISCONNECTED    —— 预留
    //   RCODE_INVALD_PARAMS   —— server::RpcRouter::paramCheck
    //   RCODE_NOT_FOUNT_SERVICE —— server::RpcRouter 找不到 method
    //   RCODE_INVALID_OPTYPE  —— server::TopicManager / PDManager
    //   RCODE_NOT_FOUND_TOPIC —— server::TopicManager
    //   RCODE_INTERNAL_ERROR  —— server::RpcRouter 回调返回值类型错误
    //
    // errReason() 将 RCode 转为中文描述，配合 ELOG 输出可读错误信息。
    // -------------------------------------------------------------------------
    enum class RCode
    {
        RCODE_OK = 0,           // 处理成功
        RCODE_PARSE_FAILED,     // 消息反序列化/解析失败
        RCODE_ERROR_MSGTYPE,    // 消息类型不匹配
        RCODE_INVALID_MSG,      // 消息格式非法（check() 校验失败）
        RCODE_DISCONNECTED,     // 连接已断开
        RCODE_INVALD_PARAMS,    // RPC 参数校验失败（RpcRouter::paramCheck）
        RCODE_NOT_FOUNT_SERVICE,// 找不到对应的 RPC 方法（RpcRouter）
        RCODE_INVALID_OPTYPE,   // 非法的操作类型（TopicManager / PDManager）
        RCODE_NOT_FOUND_TOPIC,  // 找不到对应的主题（TopicManager）
        RCODE_INTERNAL_ERROR    // 服务端内部错误（回调返回值类型不对）
    };

    // RCode → 中文描述，用于日志；未收录的枚举值返回「未知错误」
    static std::string errReason(RCode code)
    {
        static std::unordered_map<RCode, std::string> err_map = {
            {RCode::RCODE_OK, "成功处理！"},
            {RCode::RCODE_PARSE_FAILED, "消息解析失败！"},
            {RCode::RCODE_ERROR_MSGTYPE, "消息类型错误！"},
            {RCode::RCODE_INVALID_MSG, "无效消息"},
            {RCode::RCODE_DISCONNECTED, "连接已断开！"},
            {RCode::RCODE_INVALD_PARAMS, "无效的rpc参数! "},
            {RCode::RCODE_NOT_FOUNT_SERVICE, "没有找到对应的服务！"},
            {RCode::RCODE_INVALID_OPTYPE, "无效的操作类型"},
            {RCode::RCODE_NOT_FOUND_TOPIC, "没有找到对应的主题！"},
            {RCode::RCODE_INTERNAL_ERROR, "服务端内部错误"}};
        auto it = err_map.find(code);
        if (it == err_map.end())
        {
            return "未知错误! ";
        }
        return it->second;
    }

    // -------------------------------------------------------------------------
    // RType —— 请求发送模式（Request Type）
    //
    // 仅 client::Requestor 内部使用，不出现在网络报文中。
    // 区分客户端发请求后如何等待响应：
    //
    //   REQ_ASYNC (0)    —— 同步模式
    //     Requestor 保存 std::promise，调用 future.get() 阻塞等待
    //     RpcCaller::call(req, rsp) 使用此模式
    //
    //   REQ_CALLBACK (1) —— 回调模式
    //     Requestor 保存用户传入的 std::function 回调
    //     RpcCaller::call(req, callback) 使用此模式，响应到达时异步触发
    //
    // 无论哪种模式，都依赖 UUID 生成的 rid 在 _request_desc 映射表中匹配响应。
    // -------------------------------------------------------------------------
    enum class RType
    {
        REQ_ASYNC = 0, 
        REQ_CALLBACK 
    };

    // -------------------------------------------------------------------------
    // TopicOptype —— 主题操作类型
    //
    // TopicRequest Body 中 optype 字段的取值。
    // server::TopicManager 收到请求后 switch(optype) 分发到具体处理函数。
    //
    // 操作流程（test3）：
    //   TOPIC_CREATE (0)    —— 客户端创建主题
    //   TOPIC_REMOVE (1)    —— 客户端删除主题
    //   TOPIC_SUBSCRIBE (2) —— 客户端订阅，服务端记录该连接为 Subscriber
    //   TOPIC_CANCEL (3)    —— 客户端取消订阅
    //   TOPIC_PUBLISH (4)   —— 客户端发布消息；或服务端 pushMessage 推送给订阅者
    //
    // 注意：服务端向订阅者推送时，也构造 TopicRequest（optype=TOPIC_PUBLISH），
    // 客户端以 MType::REQ_TOPIC 注册 Handler 接收推送（见 rpc_client.hpp）。
    // -------------------------------------------------------------------------
    enum class TopicOptype
    {
        TOPIC_CREATE = 0,   // 创建主题
        TOPIC_REMOVE,       // 删除主题
        TOPIC_SUBSCRIBE,    // 订阅主题（服务端记录 Subscriber 连接）
        TOPIC_CANCEL,       // 取消订阅
        TOPIC_PUBLISH       // 发布消息（服务端广播给所有 Subscriber）
    };

    // -------------------------------------------------------------------------
    // ServiceOptype —— 服务注册/发现操作类型
    //
    // ServiceRequest / ServiceResponse Body 中 optype 字段的取值。
    // 支撑 test2 的服务注册发现流程：
    //
    //   值   名称              方向                    说明
    //   ─────────────────────────────────────────────────────────────────
    //   0    SERVICE_REGISTRY  Provider → Registry     注册自己的 method + host
    //   1    SERVICE_DISCOVER  Discoverer → Registry   查询某 method 的 Provider 列表
    //   2    SERVICE_ONLINE    Registry → Discoverer   通知某 Provider 上线
    //   3    SERVICE_OFFLINE   Registry → Discoverer   通知某 Provider 下线
    //   4    SERVICE_UNKONW    错误响应                非法 optype 时使用
    //
    // 使用模块：
    //   client::Provider    —— 发 SERVICE_REGISTRY
    //   client::Discoverer  —— 发 SERVICE_DISCOVER；收 ONLINE/OFFLINE 通知
    //   server::PDManager   —— 处理全部操作，维护 Provider 与 Discoverer 映射
    // -------------------------------------------------------------------------
    enum class ServiceOptype
    {
        SERVICE_REGISTRY = 0,   // Provider 向注册中心注册服务
        SERVICE_DISCOVER,       // Discoverer 查询 Provider 地址列表
        SERVICE_ONLINE,         // 注册中心通知 Discoverer：某 Provider 上线
        SERVICE_OFFLINE,        // 注册中心通知 Discoverer：某 Provider 下线
        SERVICE_UNKONW          // 未知操作（错误响应时使用，注意拼写为 UNKONW）
    };
}