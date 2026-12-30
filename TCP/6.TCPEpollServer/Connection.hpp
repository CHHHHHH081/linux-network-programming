#pragma once
#include "Socket.hpp"
#include "Reactor.hpp"

using namespace SocketModule;

using handler_t = std::function<std::string(std::string &)>;

class Reactor;

// 封装fd, 一个fd一套缓冲区
// 基类, 后续可由用于IO的fd和用于listen的fd继承
class Connection
{
public:
    Connection()
        : _owner(nullptr), _sockfd(-1), _event(0)
    {
    }
    virtual ~Connection() = default;

    virtual void Receiver() = 0;
    virtual void Sender() = 0;
    virtual void Excepter() = 0;

    void SetEvent(uint32_t event) { _event = event; }
    uint32_t GetEvent() { return _event; }

    void Setfd(int fd) { _sockfd = fd; }
    // 必须虚函数: Reactor 持有的是 Connection*, 否则 Listener::Getfd 不会被调用,
    // 会拿到未初始化的 Connection::_sockfd
    virtual int Getfd() { return _sockfd; }

    void SetOwner(Reactor *owner) { _owner = owner; }
    Reactor *GetOwner() { return _owner; }

private:
    Reactor *_owner;
    int _sockfd;
    uint32_t _event;
};
