#pragma once

#include "Socket.hpp"
#include <poll.h>
#include <memory>
#include <unistd.h>
#include <string>

using namespace SocketModule;

class PollServer
{
    const static int defaultfd = -1;
    const static int size = 4096;

public:
    PollServer(uint16_t port)
        : _listensock(std::make_unique<TCPSocket>()), _isrunning(false)
    {
        _listensock->BuildTCPSocketMethod(port);
        for (int i = 0; i < size; i++)
        {
            _fds[i].fd = defaultfd;
            _fds[i].events = 0;
            _fds[i].revents = 0;
        }
        _fds[0].fd = _listensock->Fd();
        _fds[0].events |= POLL_IN;
        _fds[0].revents = 0;
    }

    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            Printfd();
            int n = poll(_fds, size, 1000);
            switch (n)
            {
            case -1:
                LOG(Loglevel::ERROR) << "poll error";
                break;
            case 0:
                LOG(Loglevel::INFO) << "timeout...";
                break;
            default:
                LOG(Loglevel::INFO) << "event comming...";
                Dispatcher();
                break;
            }
        }
        _isrunning = false;
    }

    void Dispatcher()
    {
        for (int i = 0; i < size; i++)
        {
            if (_fds[i].fd == defaultfd)
                continue;
            if (_fds[i].revents & POLL_IN)
            {
                if (_fds[i].fd == _listensock->Fd())
                    Accepter();
                else
                    Receiver(i);
            }
        }
    }

    void Accepter()
    {
        InetAddr client;
        int fd = _listensock->AcceptOrDie(&client);
        if (fd >= 0)
        {
            LOG(Loglevel::INFO) << "accept success, client: " << client.AddrString();
            int i = 0;
            for (; i < size; i++)
            {
                // 是defaultfd说明找到位置了
                if (_fds[i].fd == defaultfd)
                    break;
            }
            // i为size说明没找到
            if (i == size)
            {
                LOG(Loglevel::WARNING) << "_fds is full";
                close(fd);
                return;
            }
            else
            {
                _fds[i].fd = fd;
                _fds[i].events |= POLL_IN;
                _fds[i].revents = 0;
            }
        }
    }

    void Receiver(int pos)
    {
        // 读事件就绪
        char buf[1024];
        int fd = _fds[pos].fd;
        ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
        if (n > 0)
        {
            buf[n] = 0;
            std::cout << "client says # " << buf << std::endl;
        }
        else if (n == 0)
        {
            LOG(Loglevel::INFO) << "client quit...";
            close(fd);
            _fds[pos].fd = defaultfd;
        }
        else
        {
            LOG(Loglevel::ERROR) << "recv error";
            close(fd);
            _fds[pos].fd = defaultfd;
        }
    }

    void Printfd()
    {
        for (int i = 0; i < size; i++)
        {
            if (_fds[i].fd == defaultfd)
                continue;
            std::cout << _fds[i].fd << ' ';
        }
        std::cout << "\r\n";
    }

private:
    std::unique_ptr<Socket> _listensock;
    struct pollfd _fds[size];
    bool _isrunning;
};
