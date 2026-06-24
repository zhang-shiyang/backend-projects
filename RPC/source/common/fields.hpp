/*
    fields.hpp: 协议字典层
    定义两类:
    1. Json消息体中的字段名(KEY_* 宏)
    2. 枚举类型(消息类型、错误码、操作类型)
*/

#pragma once
#include <string>
#include <unordered_map>

namespace rpc
{
// Json 字段名宏
#define KEY_METHOD "method"       // 方法名(如"Add")
#define KEY_PARAMS "parameters"   // 参数字段(Json对象)
#define KEY_TOPIC_KEY "topic_key" // 主题名称(如"hello")
#define KEY_TOPIC_MSG "topic_msg" // 发布的消息内容(字符串)
#define KEY_OPTYPE "optype"       // 操作类型
#define KEY_HOST "host"           // 主机地址
#define KEY_HOST_IP "ip"          // IP地址
#define KEY_HOST_PORT "port"      // 端口号
#define KEY_RCODE "rcode"         // 结果状态码
#define KEY_RESULT "result"       // 业务返回值

    // 消息类型(Message Type)
    enum class MType
    {
        REQ_RPC = 0,
        RSP_RPC,
        REQ_TOPIC,
        RSP_TOPIC,
        REQ_SERVICE,
        RSP_SERVICE
    };

    // 响应状态码(Result Code)
    enum class RCode
    {
        RCODE_OK = 0,
        RCODE_PARSE_FAILED,
        RCODE_ERROR_MSGTYPE,
        RCODE_INVALID_MSG,
        RCODE_DISCONNECTED,
        RCODE_INVALD_PARAMS,
        RCODE_NOT_FOUNT_SERVICE,
        RCODE_INVALID_OPTYPE,
        RCODE_NOT_FOUND_TOPIC,
        RCODE_INTERNAL_ERROR
    };

    // 将RCode转换为中文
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

    // 请求发送模式(Request Type)
    enum class RType
    {
        REQ_ASYNC = 0, // 同步模式
        REQ_CALLBACK   // 回调模式
    };

    // 主题操作类型
    enum class TopicOptype
    {
        TOPIC_CREATE = 0,
        TOPIC_REMOVE,
        TOPIC_SUBSCRIBE, // 订阅主题
        TOPIC_CANCEL,    // 取消订阅
        TOPIC_PUBLISH    // 发布消息
    };

    // 服务操作类型
    enum class ServiceOptype
    {
        SERVICE_REGISTRY = 0, // 注册服务
        SERVICE_DISCOVER,     // 发现服务
        SERVICE_ONLINE,       // 服务上线
        SERVICE_OFFLINE,      // 服务下线
        SERVICE_UNKONW        // 未知服务
    };
}