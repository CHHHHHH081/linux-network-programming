#pragma once
#include "Connection.hpp"
#include "Channel.hpp"
#include "Socket.hpp"

// listener继承自connection, 用于监听
// 因此Receiver与Sender不用实现
class Listener : public Connection
{
public:
    Listener(uint16_t port)
        : _port(port), _listener(std::make_unique<TCPSocket>())
    {
        _listener->BuildTCPSocketMethod(_port);
        SetEvent(EPOLLIN);
        SetNonBlock(_listener->Fd());
    }

    void Receiver() override
    {
        InetAddr client;
        while (true)
        {
            int fd = _listener->AcceptOrDie(&client);
            if (fd < 0)
            {
                if (fd == ACCEPT_DONE)
                    break;
                else if (fd == ACCEPT_INTR)
                    continue;
                else
                    break;
            }
            else
            {
                // 获取到正常链接, 交付上层Reactor
                LOG(Loglevel::DEBUG) << "accept success";
                std::shared_ptr<Connection> chp = std::make_shared<Channel>(fd, client);
                GetOwner()->AddConnection(chp);
            }
        }
    }
    void Sender() override
    {
    }
    void Excepter() override
    {
    }

    int Getfd() override { return _listener->Fd(); }

private:
    uint16_t _port;
    std::unique_ptr<Socket> _listener;
};
