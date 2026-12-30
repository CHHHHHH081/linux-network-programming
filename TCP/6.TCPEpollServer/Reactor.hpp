#pragma once
#include "Socket.hpp"
#include "Connection.hpp"
#include "Epoller.hpp"
#include <unordered_map>

using namespace LogModule;
using namespace SocketModule;

class Reactor
{
    static const int recv_num = 128;

private:
    bool IsConnEmpty() { return _conn.empty(); }

    bool IsConnExist(int sockfd) { return _conn.count(sockfd) > 0; }

    bool IsConnExist(std::shared_ptr<Connection> conn)
    {
        return conn && _conn.count(conn->Getfd()) > 0;
    }

    void Dispatcher(int n)
    {
        // LOG(Loglevel::DEBUG) << "Dispatcher... n: " << n;
        if (n <= 0)
            return;
        for (int i = 0; i < n; i++)
        {
            int sockfd = _revents[i].data.fd;
            uint32_t event = _revents[i].events;

            auto it = _conn.find(sockfd);
            if (it == _conn.end() || !it->second)
                continue;
            // 持有 shared_ptr, 防止 Receiver/Sender 内移除连接导致对象提前析构
            std::shared_ptr<Connection> conn = it->second;

            // 注意这里必须是位与 &, 不是位或 |
            // 有错误或挂断时按读写就绪处理, 交给对应 Connection 收尾
            if (event & (EPOLLERR | EPOLLHUP))
                event |= (EPOLLIN | EPOLLOUT);

            if (event & EPOLLIN)
            {
                // 读事件就绪
                LOG(Loglevel::DEBUG) << "recv ready...";
                conn->Receiver();
            }
            if (event & EPOLLOUT)
            {
                // 写事件就绪
                LOG(Loglevel::DEBUG) << "send ready...";
                conn->Sender();
            }
        }
    }

    int LoopOnce() { return _epoller_ptr->Wait(_revents, recv_num); }

public:
    Reactor()
        : _epoller_ptr(std::make_unique<Epoller>()), _isrunning(false)
    {
    }

    void Loop()
    {
        if (IsConnEmpty())
            return;
        _isrunning = true;
        while (_isrunning)
        {
            int n = LoopOnce();
            if (n < 0)
            {
                if (errno == EINTR)
                    continue;
                LOG(Loglevel::ERROR) << "epoll wait errno: " << errno;
                break;
            }
            Dispatcher(n);
        }
        _isrunning = false;
    }

    // 将对应connection注册到TCPServer中, 并写透到_epoll_ptr epoll内核中
    void AddConnection(std::shared_ptr<Connection> &conn)
    {
        if (IsConnExist(conn))
        {
            LOG(Loglevel::WARNING) << "connection exist";
            return;
        }
        int sockfd = conn->Getfd();
        uint32_t event = conn->GetEvent();
        // 注册connection
        _conn[sockfd] = conn;
        _conn[sockfd]->SetOwner(this);
        // 写透内核
        _epoller_ptr->AddEvent(sockfd, event);
        LOG(Loglevel::DEBUG) << "add conn success, fd: " << sockfd << ", event: " << event;
    }

    // 连接关闭时从 epoll 和 map 中移除
    void RemoveConnection(int sockfd)
    {
        _epoller_ptr->DelEvent(sockfd);
        _conn.erase(sockfd);
        LOG(Loglevel::DEBUG) << "remove conn, fd: " << sockfd;
    }

    ~Reactor()
    {
    }

private:
    std::unique_ptr<Epoller> _epoller_ptr;
    std::unordered_map<int, std::shared_ptr<Connection>> _conn;
    struct epoll_event _revents[recv_num];
    bool _isrunning;
};
