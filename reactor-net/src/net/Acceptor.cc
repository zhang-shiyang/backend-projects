#include "reactor/net/Acceptor.h"

#include <cstdlib>

#include "reactor/base/Log.h"

namespace reactor {

int Acceptor::CreateListenSocket(int port) {
    Socket sock;
    bool ret = sock.CreateServer(static_cast<uint16_t>(port), "0.0.0.0", true);
    if (!ret) {
        REACTOR_ERR_LOG("ACCEPTOR CREATE SERVER FAILED ON PORT %d", port);
        abort();
    }
    return sock.ReleaseFd();
}

Acceptor::Acceptor(EventLoop *loop, int port)
    : _socket(CreateListenSocket(port)), _loop(loop), _channel(loop, _socket.Fd()) {
    _channel.SetReadCallback(std::bind(&Acceptor::HandleRead, this));
}

Acceptor::~Acceptor() { _channel.Remove(); }

void Acceptor::HandleRead() {
    while (true) {
        int newfd = _socket.Accept();
        if (newfd < 0) {
            break;
        }
        if (_accept_callback) _accept_callback(newfd);
    }
}

void Acceptor::SetAcceptCallback(const AcceptCallback &cb) { _accept_callback = cb; }

void Acceptor::Listen() { _channel.EnableRead(); }

}  // namespace reactor
