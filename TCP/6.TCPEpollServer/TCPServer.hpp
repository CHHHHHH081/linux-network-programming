#pragma once
#include "Socket.hpp"
#include "Connection.hpp"
#include "Epoller.hpp"
#include <unordered_map>

using namespace LogModule;
using namespace SocketModule;

class TCPServer
{
public:
    TCPServer()
    {
    }
    ~TCPServer()
    {
    }

private:
    std::shared_ptr<Epoller> _epoller_ptr;
    std::unordered_map<int, std::shared_ptr<Connection>> _conn;
};
