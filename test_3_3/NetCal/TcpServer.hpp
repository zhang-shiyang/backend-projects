#pragma once

#include<iostream>
#include<memory>
#include<sys/wait.h>
#include<functional>
#include"Socket.hpp"
#include"Log.hpp"

using namespace SocketModule;
using namespace LogModule;

using ioservice_t = std::function<void(std::shared_ptr<Socket> &sock, InetAddr &client)>;

class TcpServer
{

private:
    uint16_t _port;
};