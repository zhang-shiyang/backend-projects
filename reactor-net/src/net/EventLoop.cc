#include "reactor/net/EventLoop.h"

#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <sys/eventfd.h>
#include <unistd.h>

#include "reactor/base/Log.h"

namespace reactor {

EventLoop::EventLoop()
    : _thread_id(std::this_thread::get_id()),
      _event_fd(CreateEventFd()),
      _event_channel(new Channel(this, _event_fd)),
      _timer_wheel(this) {
    _event_channel->SetReadCallback(std::bind(&EventLoop::ReadEventFd, this));
    _event_channel->EnableRead();
}

void EventLoop::RunAllTask() {
    std::vector<Functor> functor;
    {
        std::unique_lock<std::mutex> lock(_mutex);
        _tasks.swap(functor);
    }
    for (auto &f : functor) {
        f();
    }
}

int EventLoop::CreateEventFd() {
    int efd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (efd < 0) {
        REACTOR_ERR_LOG("CREATE EVENTFD FAILED!!");
        abort();
    }
    return efd;
}

void EventLoop::ReadEventFd() {
    uint64_t res = 0;
    int ret = read(_event_fd, &res, sizeof(res));
    if (ret < 0) {
        if (errno == EINTR || errno == EAGAIN) {
            return;
        }
        REACTOR_ERR_LOG("READ EVENTFD FAILED!");
        abort();
    }
}

void EventLoop::WakeUpEventFd() {
    uint64_t val = 1;
    int ret = write(_event_fd, &val, sizeof(val));
    if (ret < 0) {
        if (errno == EINTR) {
            return;
        }
        REACTOR_ERR_LOG("WRITE EVENTFD FAILED!");
        abort();
    }
}

void EventLoop::Start() {
    while (1) {
        std::vector<Channel *> actives;
        _poller.Poll(&actives);
        for (auto &channel : actives) {
            channel->HandleEvent();
        }
        RunAllTask();
    }
}

bool EventLoop::IsInLoop() const { return (_thread_id == std::this_thread::get_id()); }

void EventLoop::AssertInLoop() const { assert(_thread_id == std::this_thread::get_id()); }

void EventLoop::RunInLoop(const Functor &cb) {
    if (IsInLoop()) {
        cb();
        return;
    }
    QueueInLoop(cb);
}

void EventLoop::QueueInLoop(const Functor &cb) {
    {
        std::unique_lock<std::mutex> lock(_mutex);
        _tasks.push_back(cb);
    }
    WakeUpEventFd();
}

void EventLoop::UpdateEvent(Channel *channel) { _poller.UpdateEvent(channel); }

void EventLoop::RemoveEvent(Channel *channel) { _poller.RemoveEvent(channel); }

void EventLoop::TimerAdd(uint64_t id, uint32_t delay, const TaskFunc &cb) {
    _timer_wheel.TimerAdd(id, delay, cb);
}

void EventLoop::TimerRefresh(uint64_t id) { _timer_wheel.TimerRefresh(id); }

void EventLoop::TimerCancel(uint64_t id) { _timer_wheel.TimerCancel(id); }

bool EventLoop::HasTimer(uint64_t id) const { return _timer_wheel.HasTimer(id); }

}  // namespace reactor
