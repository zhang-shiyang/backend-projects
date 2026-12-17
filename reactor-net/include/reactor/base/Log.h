#pragma once

#include <atomic>
#include <cstdio>
#include <ctime>
#include <pthread.h>

namespace reactor {

enum class LogLevel {
    kDebug = 0,
    kInfo = 1,
    kError = 2,
    kOff = 3,
};

inline std::atomic<int> &GlobalLogLevel() {
    static std::atomic<int> level(static_cast<int>(LogLevel::kInfo));
    return level;
}

inline void SetLogLevel(LogLevel level) {
    GlobalLogLevel().store(static_cast<int>(level), std::memory_order_relaxed);
}

inline LogLevel GetLogLevel() {
    return static_cast<LogLevel>(GlobalLogLevel().load(std::memory_order_relaxed));
}

}  // namespace reactor

#define REACTOR_LOG(level, tag, format, ...)                                                           \
    do {                                                                                               \
        if (static_cast<int>(level) < static_cast<int>(::reactor::GetLogLevel())) break;               \
        time_t t = time(nullptr);                                                                      \
        struct tm ltm;                                                                                 \
        localtime_r(&t, &ltm);                                                                         \
        char tmp[32] = {0};                                                                            \
        strftime(tmp, sizeof(tmp) - 1, "%H:%M:%S", &ltm);                                              \
        fprintf(stdout, "[%s %p %s %s:%d] " format "\n", tag, (void *)pthread_self(), tmp, __FILE__,   \
                __LINE__, ##__VA_ARGS__);                                                              \
    } while (0)

#define REACTOR_DBG_LOG(format, ...) REACTOR_LOG(::reactor::LogLevel::kDebug, "DBG", format, ##__VA_ARGS__)
#define REACTOR_INF_LOG(format, ...) REACTOR_LOG(::reactor::LogLevel::kInfo, "INF", format, ##__VA_ARGS__)
#define REACTOR_ERR_LOG(format, ...) REACTOR_LOG(::reactor::LogLevel::kError, "ERR", format, ##__VA_ARGS__)
