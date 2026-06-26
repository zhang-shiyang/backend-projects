/*
 * =========================================================================
 * detail.hpp —— 基础工具层（横切基础设施）
 *
 * 【在框架中的位置】
 *
 *   fields.hpp   → 协议枚举与 JSON 字段名（不依赖本文件）
 *   detail.hpp   → 本文件：日志 / JSON / UUID 三类工具
 *   abstract.hpp → 抽象接口（不直接依赖本文件，但业务层会打日志）
 *   message.hpp  → JsonMessage 调用 JSON::serialize / unserialize
 *   net.hpp      → LVProtocol 大量使用 DLOG 调试协议解析过程
 *   各 client/server 模块 → 发请求时调用 UUID::uuid()，错误路径用 ELOG
 *
 * 【设计原则】
 *   本文件不包含任何 RPC 业务逻辑，只提供被上层复用的「横切能力」：
 *     1. 日志输出   —— DLOG / ILOG / ELOG 宏
 *     2. JSON 转换  —— JSON::serialize / unserialize（消息 Body 的序列化）
 *     3. 请求 ID    —— UUID::uuid()（Requestor 请求-响应匹配的唯一标识）
 *
 * 【三大工具与框架的关系】
 *
 *   工具          谁在用                          解决什么问题
 *   ─────────────────────────────────────────────────────────────────
 *   DLOG/ILOG/ELOG  net.hpp、message.hpp、        开发期可观测性：协议解析、
 *                   rpc_caller.hpp、各 test       校验失败、业务流程追踪
 *   JSON            JsonMessage::serialize()      Json::Value ↔ string，
 *                   / unserialize()               作为 LV 协议的 body 段
 *   UUID            RpcCaller、Provider、         客户端生成 rid，服务端响应
 *                   Discoverer、TopicManager      原样带回，Requestor 据此匹配
 *
 * 【典型调用链】
 *
 *   发 RPC 请求：
 *     RpcCaller → UUID::uuid() 生成 rid
 *              → JSON 字段写入 _body（不经过 JSON 类，直接操作 Json::Value）
 *              → JsonMessage::serialize() → JSON::serialize(_body) → 二进制发送
 *
 *   收 RPC 响应：
 *     LVProtocol → JSON::unserialize(body, _body) → Requestor::onResponse(rid)
 * =========================================================================
 */
#pragma once

#include <iostream>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>
#include <memory>
#include <random>
#include <sstream>
#include <atomic>
#include <iomanip>
#include <jsoncpp/json/json.h>

namespace rpc
{
// =========================================================================
// 一、日志模块
//
// 通过宏在 stdout 打印带时间戳、源文件名、行号的格式化日志。
// 输出格式示例：
//   [06-26 14:30:01][net.hpp:77] total_len:42
//
// 级别（数值越大越严重）：
//   LDBG(0) < LINF(1) < LERR(2)
//
// LDEFAULT 控制最低输出级别，默认为 LDBG（全部输出）。
// 发布环境可将 LDEFAULT 改为 LINF 或 LERR 以减少日志量。
//
// 使用约定（全项目统一）：
//   DLOG —— 调试细节：协议长度、缓冲区是否够一条消息等（net.hpp 最多）
//   ILOG —— 正常业务：注册成功、收到主题推送等（test / 业务模块）
//   ELOG —— 错误路径：check() 失败、类型转换失败、找不到 Handler 等
//
// 注意：LOG 宏使用 localtime_r（POSIX 线程安全 API），在 Linux 下编译运行。
// =========================================================================
#define LDBG 0 // Debug: 调试信息
#define LINF 1 // Info: 一般信息
#define LERR 2 // Error: 错误信息

#define LDEFAULT LDBG // 当前日志输出阈值（level >= LDEFAULT 才会打印）

// 通用日志宏：printf 风格格式化，自动附带 [时间][文件:行号] 前缀
#define LOG(level, format, ...)                                                                       \
    {                                                                                                 \
        if (level >= LDEFAULT)                                                                        \
        {                                                                                             \
            time_t t = time(NULL);                                                                    \
            struct tm lt;                                                                             \
            localtime_r(&t, &lt); /* POSIX 线程安全的时间转换 */                                       \
            char time_tmp[32] = {0};                                                                  \
            strftime(time_tmp, 31, "%m-%d %T", &lt);                                                  \
            fprintf(stdout, "[%s][%s:%d] " format "\n", time_tmp, __FILE__, __LINE__, ##__VA_ARGS__); \
        }                                                                                             \
    }

#define DLOG(format, ...) LOG(LDBG, format, ##__VA_ARGS__)
#define ILOG(format, ...) LOG(LINF, format, ##__VA_ARGS__)
#define ELOG(format, ...) LOG(LERR, format, ##__VA_ARGS__)

    // =========================================================================
    // 二、JSON 工具类
    //
    // 封装 JsonCpp 库，为消息层提供统一的序列化/反序列化接口。
    // 本框架所有消息的 Body 都是 JSON 对象，最终都通过此类与 string 互转。
    //
    // 调用链：
    //   发送：Message::serialize()
    //           → JSON::serialize(_body, body_str)
    //           → LVProtocol 将 body_str 拼入二进制报文
    //
    //   接收：LVProtocol 从缓冲区取出 body 字符串
    //           → Message::unserialize(body_str)
    //           → JSON::unserialize(body_str, _body)
    //
    // 失败处理：
    //   返回 false 并打印错误到 stdout；
    //   JsonMessage::serialize() 收到 false 时返回空字符串；
    //   LVProtocol::onMessage() 收到 false 时记录 ELOG 并丢弃该消息。
    // =========================================================================
    class JSON
    {
    public:
        // Json::Value → JSON 字符串
        // 使用 JsonCpp StreamWriter，输出紧凑格式（无多余换行）
        static bool serialize(const Json::Value &val, std::string &body)
        {
            std::stringstream ss;
            Json::StreamWriterBuilder swb;                                 
            std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter()); 
            int ret = sw->write(val, &ss);
            if (ret != 0)
            {
                std::cout << "json serialize failed!\n";
                return false;
            }
            body = ss.str();
            return true;
        }

        // JSON 字符串 → Json::Value
        // 使用 JsonCpp CharReader 解析，失败时 errs 携带具体原因
        static bool unserialize(const std::string &body, Json::Value &val)
        {
            Json::CharReaderBuilder crb;                               
            std::unique_ptr<Json::CharReader> cr(crb.newCharReader());
            std::string errs;
            bool ret = cr->parse(body.c_str(), body.c_str() + body.size(), &val, &errs);
            if (ret == false)
            {
                std::cout << "json unserialize failed: " << errs << std::endl;
                return false;
            }
            return true;
        }
    };

    // =========================================================================
    // 三、UUID 工具类
    //
    // 生成请求唯一 ID（rid），贯穿客户端「发请求 → 等响应」的完整链路：
    //
    //   1. 客户端构造请求时：msg->setId(UUID::uuid())
    //      调用方：RpcCaller、Provider、Discoverer、TopicManager
    //
    //   2. Requestor::newDescribe 以 rid 为 key 存入 _request_desc 映射表
    //      同步模式保存 std::promise，回调模式保存用户 callback
    //
    //   3. LV 协议将 rid 写入报文头部（与 mtype 并列，不在 JSON body 内）
    //
    //   4. 服务端处理完毕后：msg_rsp->setId(req->rid()) 原样带回
    //
    //   5. Requestor::onResponse 用 rid 查找映射表，唤醒 future 或触发回调
    //
    // ID 格式（两段拼接，形似 UUID 但非 RFC 4122 标准）：
    //   [8 字节随机十六进制，含 '-' 分隔] + "-" + [8 字节原子递增序号]
    //   例：a3f2-1b4c-d5e6-f708-00000000-00000001
    //
    // 唯一性保证：随机段防冲突 + 原子 seq 防同一微秒内重复，对本框架足够。
    // =========================================================================
    class UUID
    {
    public:
        static std::string uuid()
        {
            std::stringstream ss;

            // 第一段：8 个随机字节 → 十六进制，第 4、6 字节前插入 '-'
            std::random_device rd;                                  
            std::mt19937 generator(rd());                            
            std::uniform_int_distribution<int> distribution(0, 255); 
            for (int i = 0; i < 8; i++)
            {
                if (i == 4 || i == 6)
                    ss << "-";
                ss << std::setw(2) << std::setfill('0') << std::hex << distribution(generator);
            }
            ss << "-";

            // 第二段：进程内原子递增序号（8 字节大端十六进制），彻底避免碰撞
            static std::atomic<size_t> seq(1);
            size_t cur = seq.fetch_add(1);
            for (int i = 7; i >= 0; i--)
            {
                if (i == 5)
                    ss << "-";
                ss << std::setw(2) << std::setfill('0') << std::hex << ((cur >> (i * 8)) & 0xFF);
            }
            return ss.str();
        }
    };
}