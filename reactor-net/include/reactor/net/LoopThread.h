#pragma once

#include <condition_variable>
#include <mutex>
#include <thread>

namespace reactor {

class EventLoop;

class LoopThread {
private:
    std::mutex _mutex;
    std::condition_variable _cond;
    EventLoop *_loop;
    std::thread _thread;

private:
    void ThreadEntry();

public:
    LoopThread();
    EventLoop *GetLoop();
};

}  // namespace reactor
