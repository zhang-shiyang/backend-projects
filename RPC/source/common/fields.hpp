#pragma once
#include <string>
#include <unordered_map>

namespace rpc
{
    // JSON 字段名宏（KEY_*）
    // 消息 Body 序列化为 JSON 对象后，以下宏即 JSON 中的 key 名称。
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

    // 消息类型（Message Type）
    enum class MType
    {
        REQ_RPC = 0, // RPC调用请求
        RSP_RPC,     // RPC调用响应
        REQ_TOPIC,   // 主题业务请求（创建/订阅/发布等）
        RSP_TOPIC,   // 主题操作结果响应
        REQ_SERVICE, // 服务注册/发现/上下线请求
        RSP_SERVICE  // 服务注册发现响应
    };

    // RCode —— 响应状态码（Result Code）
    enum class RCode
    {
        RCODE_OK = 0,            // 处理成功
        RCODE_PARSE_FAILED,      // 消息解析失败
        RCODE_ERROR_MSGTYPE,     // 消息类型不匹配
        RCODE_INVALID_MSG,       // 非法消息结构
        RCODE_DISCONNECTED,      // 连接已断开
        RCODE_INVALD_PARAMS,     // RPC参数校验失败
        RCODE_NOT_FOUNT_SERVICE, // 找不到对应RPC服务方法
        RCODE_INVALID_OPTYPE,    // 非法的操作类型
        RCODE_NOT_FOUND_TOPIC,   // 目标主题不存在
        RCODE_INTERNAL_ERROR     // 服务端内部异常
    };

    // 将错误码转为中文错误描述字符串，用于日志打印
    static std::string errReason(RCode code)
    {
        // 错误码-描述映射表
        static std::unordered_map<RCode, std::string> err_map =
            {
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

    // 请求模式枚举，仅客户端Requestor内部使用，不参与网络传输
    enum class RType
    {
        REQ_ASYNC = 0, // 异步请求，无回调等待
        REQ_CALLBACK   // 回调模式请求，收到响应执行注册回调
    };

    // TopicOptype —— 主题操作类型
    enum class TopicOptype
    {
        TOPIC_CREATE = 0, // 创建主题
        TOPIC_REMOVE,     // 删除主题
        TOPIC_SUBSCRIBE,  // 订阅主题
        TOPIC_CANCEL,     // 取消主题订阅
        TOPIC_PUBLISH     // 向主题发布消息
    };

    // 服务注册中心相关操作类型
    enum class ServiceOptype
    {
        SERVICE_REGISTRY = 0, // 服务提供者注册服务
        SERVICE_DISCOVER,     // 客户端发起服务发现查询
        SERVICE_ONLINE,       // 服务节点上线通知
        SERVICE_OFFLINE,      // 服务节点下线通知
        SERVICE_UNKONW        // 无法识别的服务操作
    };
}
