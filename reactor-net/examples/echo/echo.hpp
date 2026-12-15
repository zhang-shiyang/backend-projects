#pragma once

#include "reactor/net/Server.h"

class EchoServer {
private:
    reactor::TcpServer _server;

private:
    void OnConnected(const reactor::ConnectionPtr &conn) {
        REACTOR_DBG_LOG("NEW CONNECTION:%p", conn.get());
    }
    void OnClosed(const reactor::ConnectionPtr &conn) {
        REACTOR_DBG_LOG("CLOSE CONNECTION:%p", conn.get());
    }
    void OnMessage(const reactor::ConnectionPtr &conn, reactor::Buffer *buf) {
        conn->Send(buf->ReadPosition(), buf->ReadableSize());
        buf->MoveReadOffset(buf->ReadableSize());
        conn->Shutdown();
    }

public:
    explicit EchoServer(int port) : _server(port) {
        _server.SetThreadCount(2);
        _server.EnableInactiveRelease(10);
        _server.SetClosedCallback(
            std::bind(&EchoServer::OnClosed, this, std::placeholders::_1));
        _server.SetConnectedCallback(
            std::bind(&EchoServer::OnConnected, this, std::placeholders::_1));
        _server.SetMessageCallback(
            std::bind(&EchoServer::OnMessage, this, std::placeholders::_1, std::placeholders::_2));
    }
    void Start() { _server.Start(); }
};
