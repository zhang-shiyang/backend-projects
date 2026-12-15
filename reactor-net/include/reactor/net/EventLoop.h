#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "reactor/net/Channel.h"
#include "reactor/net/Poller.h"
#include "reactor/net/TimerWheel.h"

namespace reactor {

class EventLoop {
public:
    using Functor = std::function<void()>;

private:
    std::thread::id _thread_id;
    int _event_fd;
    std::unique_ptr<Channel> _event_channel;
    Poller _poller;
    std::vector<Functor> _tasks;
    std::mutex _mutex;
    TimerWheel _timer_wheel;

private:
    void RunAllTask();
    static int CreateEventFd();
    void ReadEventFd();
    void WakeUpEventFd();

public:
    EventLoop();

    void Start();

    bool IsInLoop() const;
    void AssertInLoop() const;

    void RunInLoop(const Functor &cb);
    void QueueInLoop(const Functor &cb);

    void UpdateEvent(Channel *channel);
    void RemoveEvent(Channel *channel);

    void TimerAdd(uint64_t id, uint32_t delay, const TaskFunc &cb);
    void TimerRefresh(uint64_t id);
    void TimerCancel(uint64_t id);
    bool HasTimer(uint64_t id) const;
};

}  // namespace reactor
