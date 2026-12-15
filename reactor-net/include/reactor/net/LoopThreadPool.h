#pragma once

#include <vector>

#include "reactor/net/LoopThread.h"

namespace reactor {

class EventLoop;

class LoopThreadPool {
private:
    int _thread_count;
    int _next_idx;
    EventLoop *_baseloop;
    std::vector<LoopThread *> _threads;
    std::vector<EventLoop *> _loops;

public:
    explicit LoopThreadPool(EventLoop *baseloop);

    void SetThreadCount(int count);
    void Create();
    EventLoop *NextLoop();
};

}  // namespace reactor
