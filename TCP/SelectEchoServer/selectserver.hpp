#pragma once

#include "Socket.hpp"
#include <memory>
#include <unistd.h>
#include <string>

using namespace SocketModule;

class SelectServer
{
    const static int defaultfd = -1;
    const static int size = sizeof(fd_set) * 8;

public:
    SelectServer(uint16_t port)
        : _listensock(std::make_unique<TCPSocket>()), _isrunning(false)
    {
        _listensock->BuildTCPSocketMethod(port);
        for (int i = 0; i < size; i++)
            _fds[i] = defaultfd;
        _fds[0] = _listensock->Fd();
    }

    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            fd_set rfds;
            FD_ZERO(&rfds);
            int max_fd = -1;
            for (int i = 0; i < size; i++)
            {
                if (_fds[i] == defaultfd)
                    continue;
                if (_fds[i] > max_fd)
                    max_fd = _fds[i];
                FD_SET(_fds[i], &rfds);
            }
            int n = select(max_fd + 1, &rfds, nullptr, nullptr, nullptr);
            switch (n)
            {
            case -1:
                LOG(Loglevel::ERROR) << "select error";
                break;
            case 0:
                LOG(Loglevel::INFO) << "timeout...";
                break;
            default:
                LOG(Loglevel::INFO) << "event comming...";
                Dispatcher(rfds);
                break;
            }
        }
        _isrunning = false;
    }

    void Dispatcher(fd_set &rfds)
    {
        for (int i = 0; i < size; i++)
        {
            if (_fds[i] == defaultfd)
                continue;
            if (FD_ISSET(_fds[i], &rfds))
            {
                if (_fds[i] == _listensock->Fd())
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
            // 获取连接完成, 不能直接IO, 因为不知道对方缓冲区就没就绪
            // 还需要select等待, 把刚才得到的读写fd (就是n) 放到数组里, 再select
            // 给n找一个位置进去
            int i = 0;
            for (; i < size; i++)
            {
                // 是defaultfd说明找到位置了
                if (_fds[i] == defaultfd)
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
                _fds[i] = fd;
            }
        }
    }

    void Receiver(int pos)
    {
        // 读事件就绪
        char buf[1024];
        int fd = _fds[pos];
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
            _fds[pos] = defaultfd;
        }
        else
        {
            LOG(Loglevel::ERROR) << "recv error";
            close(fd);
            _fds[pos] = defaultfd;
        }
    }

private:
    std::unique_ptr<Socket> _listensock;
    int _fds[size];
    bool _isrunning;
};
