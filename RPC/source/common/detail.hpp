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
// 日志级别定义
#define LDBG 0 // Debug级别：调试详细信息
#define LINF 1 // Info级别：正常业务运行信息
#define LERR 2 // Error级别：错误异常信息

#define LDEFAULT LDBG // 全局日志输出阈值，只有级别>=该值才会实际打印

// 通用日志打印宏，printf风格可变参数格式化输出  : level 日志级别  format 格式化字符串  ... 可变参数列表
// 自动拼接前缀：[时间][文件名:行号] + 日志内容
#define LOG(level, format, ...)                                                                       \
    {                                                                                                 \
        if (level >= LDEFAULT)                                                                        \
        {                                                                                             \
            time_t t = time(NULL);                                                                    \
            struct tm lt;                                                                             \
            localtime_r(&t, &lt); /* POSIX线程安全时间转换，替代非线程安全localtime */                \
            char time_tmp[32] = {0};                                                                  \
            strftime(time_tmp, 31, "%m-%d %T", &lt); /* 格式化时间：月-日 时:分:秒 */                 \
            fprintf(stdout, "[%s][%s:%d] " format "\n", time_tmp, __FILE__, __LINE__, ##__VA_ARGS__); \
        }                                                                                             \
    }

#define DLOG(format, ...) LOG(LDBG, format, ##__VA_ARGS__) // 调试日志快捷宏
#define ILOG(format, ...) LOG(LINF, format, ##__VA_ARGS__) // 信息日志快捷宏
#define ELOG(format, ...) LOG(LERR, format, ##__VA_ARGS__) // 错误日志快捷宏

    // JSON序列化/反序列化工具类，封装JsonCpp常用读写逻辑
    class JSON
    {
    public:
        // Json::Value对象序列化为JSON字符串
        static bool serialize(const Json::Value &val, std::string &body)
        {
            std::stringstream ss;
            // 先实例化一个工厂类对象
            Json::StreamWriterBuilder swb;
            // 通过工厂类对象来生产派生类对象
            std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter());
            // 将Json对象写入字符串流
            int ret = sw->write(val, &ss);
            if (ret != 0)
            {
                std::cout << "json serialize failed!\n";
                return false;
            }
            body = ss.str();
            return true;
        }

        // JSON字符串反序列化为Json::Value对象
        static bool unserialize(const std::string &body, Json::Value &val)
        {
            // 实例化一个工厂类对象
            Json::CharReaderBuilder crb;
            // 生产CharReader对象
            std::unique_ptr<Json::CharReader> cr(crb.newCharReader());
            std::string errs;
            // 解析字符串，错误信息存入errs
            bool ret = cr->parse(body.c_str(), body.c_str() + body.size(), &val, &errs);
            if (ret == false)
            {
                std::cout << "json unserialize failed: " << errs << std::endl;
                return false;
            }
            return true;
        }
    };

    // 自定义全局唯一ID生成器，用于RPC请求唯一rid
    // 生成规则：随机片段 + 进程自增序号，极大避免ID碰撞
    class UUID
    {
    public:
        // 生成一条带分隔符的唯一字符串ID
        static std::string uuid()
        {
            std::stringstream ss;

            // 第一段：8个0~255随机字节转十六进制，指定位置添加横杠分隔
            std::random_device rd;                                   // 1. 构造一个机器随机数对象
            std::mt19937 generator(rd());                            // 2. 以机器随机数为种子构造伪随机数对象
            std::uniform_int_distribution<int> distribution(0, 255); // 3. 限定随机数范围0~255（单字节）
            for (int i = 0; i < 8; i++)
            {
                if (i == 4 || i == 6)
                    ss << "-";
                // 固定两位十六进制，不足补前导0
                ss << std::setw(2) << std::setfill('0') << std::hex << distribution(generator);
            }
            ss << "-";

            // 第二段：原子自增序号，8字节大端序十六进制
            static std::atomic<size_t> seq(1); // 静态原子变量，多线程安全自增
            size_t cur = seq.fetch_add(1);
            // 从最高字节向最低字节遍历，组装大端格式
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
