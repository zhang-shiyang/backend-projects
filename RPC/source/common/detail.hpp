/*
    实现项目中用到的一些功能代码
    * 日志宏的定义
    * json的序列化和反序列化
    * uuid的生成
*/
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

#define LDBG 0
#define LINF 1
#define LERR 2

#define LDEFAULT LDUB

#define LOG(level, format, ...)                                                                       \
    {                                                                                                 \
        if (level >= LDEFAULT)                                                                        \
        {                                                                                             \
            time_t t = time(NULL);                                                                    \
            struct tm *lt = localtime(&t);                                                            \
            char time_tmp[32] = {0};                                                                  \
            strftime(time_tmp, 31, "%m-%d"                                                            \
                                   "%T",                                                              \
                     lt);                                                                             \
            fprintf(stdout, "[%s][%s:%d] " format "\n", time_tmp, __FILE__, __LINE__, ##__VA_ARGS__); \
        }                                                                                             \
    }

#define DLOG(format, ...) LOG(LDBG, format, ##__VA_ARGS__);
#define ILOG(format, ...) LOG(LINF, format, ##__VA_ARGS__);
#define ELOG(format, ...) LOG(LERR, format, ##__VA_ARGS__);

class JSON
{
public:
    static bool serialzie(const Json::Value &val, std::string &body)
    {
        std::stringstream ss;
        // 先实例化一个工厂类对象
        Json::StreamWriterBuilder swb;
    }
};
