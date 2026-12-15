#pragma once

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "reactor/net/Acceptor.h"
#include "reactor/net/Connection.h"
#include "reactor/net/EventLoop.h"
#include "reactor/net/LoopThreadPool.h"

namespace reactor {

class TcpServer {
public:
    using ConnectedCallback = std::function<void(const ConnectionPtr &)>;
    using MessageCallback = std::function<void(const ConnectionPtr &, Buffer *)>;
    using ClosedCallback = std::function<void(const ConnectionPtr &)>;
    using AnyEventCallback = std::function<void(const ConnectionPtr &)>;
    using Functor = std::function<void()>;

private:
    uint64_t _next_id;
    int _port;
    int _timeout;
    bool _enable_inactive_release;
    EventLoop _baseloop;
    Acceptor _acceptor;
    LoopThreadPool _pool;
    std::unordered_map<uint64_t, ConnectionPtr> _conns;

    ConnectedCallback _connected_callback;
    MessageCallback _message_callback;
    ClosedCallback _closed_callback;
    AnyEventCallback _event_callback;

private:
    void RunAfterInLoop(const Functor &task, int delay);
    void NewConnection(int fd);
    void RemoveConnectionInLoop(const ConnectionPtr &conn);
    void RemoveConnection(const ConnectionPtr &conn);

public:
    explicit TcpServer(int port);

    void SetThreadCount(int count);
    void SetConnectedCallback(const ConnectedCallback &cb);
    void SetMessageCallback(const MessageCallback &cb);
    void SetClosedCallback(const ClosedCallback &cb);
    void SetAnyEventCallback(const AnyEventCallback &cb);
    void EnableInactiveRelease(int timeout);

    void RunAfter(const Functor &task, int delay);
    void Start();
};

}  // namespace reactor
