#pragma once

#include <cstdio>
#include <ctime>
#include <pthread.h>

#define REACTOR_LOG_INF 0
#define REACTOR_LOG_DBG 1
#define REACTOR_LOG_ERR 2
#define REACTOR_LOG_LEVEL REACTOR_LOG_DBG

#define REACTOR_LOG(level, format, ...)                                                                \
    do {                                                                                               \
        if (level < REACTOR_LOG_LEVEL) break;                                                          \
        time_t t = time(nullptr);                                                                      \
        struct tm ltm;                                                                                 \
        localtime_r(&t, &ltm);                                                                         \
        char tmp[32] = {0};                                                                            \
        strftime(tmp, sizeof(tmp) - 1, "%H:%M:%S", &ltm);                                              \
        fprintf(stdout, "[%p %s %s:%d] " format "\n", (void *)pthread_self(), tmp, __FILE__, __LINE__, \
                ##__VA_ARGS__);                                                                        \
    } while (0)

#define REACTOR_INF_LOG(format, ...) REACTOR_LOG(REACTOR_LOG_INF, format, ##__VA_ARGS__)
#define REACTOR_DBG_LOG(format, ...) REACTOR_LOG(REACTOR_LOG_DBG, format, ##__VA_ARGS__)
#define REACTOR_ERR_LOG(format, ...) REACTOR_LOG(REACTOR_LOG_ERR, format, ##__VA_ARGS__)
