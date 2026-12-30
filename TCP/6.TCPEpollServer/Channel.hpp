#pragma once
#include <memory>
#include "Connection.hpp"
#define SIZE 1024

using handler_t = std::function<std::string(std::string &)>;

class Channel : public Connection
{
public:
    Channel(int fd, const InetAddr &client)
        : _client_addr(client)
    {
        Setfd(fd);
        SetEvent(EPOLLIN); // 新连接必须监听 EPOLLIN, 否则数据到达不会唤醒 epoll_wait
        SetNonBlock(fd);
    }

    void Receiver() override
    {
        int fd = Getfd();
        char buf[SIZE];
        while (true)
        {
            int n = recv(fd, buf, sizeof(buf) - 1, 0);
            if (n > 0)
            {
                buf[n] = 0;
                LOG(Loglevel::DEBUG) << "recv: " << buf;
                _in_buf += buf;
            }
            else if (n == 0)
            {
                // 对端关闭连接
                Excepter();
                return;
            }
            else
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                {
                    // 读完了
                    break;
                }
                else if (errno == EINTR)
                {
                    // 被打断
                    continue;
                }
                else
                {
                    // 其他异常
                    Excepter();
                    return;
                }
            }
        }
        if (!_in_buf.empty())
        {
            // _out_buf += _handler(_in_buf);
            _out_buf += _in_buf;
            _in_buf.clear();
            // // 有数据待发送, 打开 EPOLLOUT, 由 Sender 负责写
            // GetOwner()->EnableWrite(fd);
        }
    }
    void Sender() override
    {
        int fd = Getfd();
        while (!_out_buf.empty())
        {
            int n = send(fd, _out_buf.c_str(), _out_buf.size(), MSG_NOSIGNAL);
            if (n > 0)
            {
                LOG(Loglevel::DEBUG) << "send: " << _out_buf.substr(0, n);
                _out_buf.erase(0, n);
            }
            else if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                // 内核发送缓冲区满, 保留 EPOLLOUT 等下次可写
                break;
            }
            else if (n < 0 && errno == EINTR)
            {
                // 被打断
                continue;
            }
            else
            {
                // 其他异常
                Excepter();
                return;
            }
        }
        if (_out_buf.empty())
        {
            // // 没有待发数据, 取消 EPOLLOUT, 只监听 EPOLLIN
            // GetOwner()->DisableWrite(fd);
        }
    }
    // 所有异常
    void Excepter() override
    {
    }

    ~Channel() override
    {
    }

private:
    std::string _in_buf;
    std::string _out_buf;
    InetAddr _client_addr;
    handler_t _handler;
};
