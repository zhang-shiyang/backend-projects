#include <memory>
#include "Common.hpp"
#include "Socket.hpp"
#include "Connection.hpp"
#include "Epoller.hpp"

using namespace SocketModule;

// Listener 专门用来获取新连接
class Listener : public Connection
{
public:
    Listener(int port = defaultport)
        : _port(port), _listensock(std::make_unique<TcpSocket>())
    {
        _listensock->BuildTcpSocketMethod(_port);
        SetEvent(EPOLLIN);
        SetFd(_listensock->Fd());
    }

    ~Listener()
    {
    }

    void Recver()
    {
    }
    void Sender()
    {
    }
    void Excepter()
    {
    }

private:
    int _port;
    std::unique_ptr<Socket> _listensock;
};