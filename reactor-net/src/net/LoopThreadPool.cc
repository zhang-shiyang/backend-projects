#include "reactor/net/LoopThreadPool.h"

#include "reactor/net/EventLoop.h"

namespace reactor {

LoopThreadPool::LoopThreadPool(EventLoop *baseloop)
    : _thread_count(0), _next_idx(0), _baseloop(baseloop) {}

void LoopThreadPool::SetThreadCount(int count) { _thread_count = count; }

void LoopThreadPool::Create() {
    if (_thread_count > 0) {
        _threads.resize(_thread_count);
        _loops.resize(_thread_count);
        for (int i = 0; i < _thread_count; i++) {
            _threads[i] = new LoopThread();
            _loops[i] = _threads[i]->GetLoop();
        }
    }
}

EventLoop *LoopThreadPool::NextLoop() {
    if (_thread_count == 0) {
        return _baseloop;
    }
    _next_idx = (_next_idx + 1) % _thread_count;
    return _loops[_next_idx];
}

}  // namespace reactor
