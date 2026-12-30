#pragma once
#include <sys/epoll.h>
#include <cerrno>
#include "Socket.hpp"
#include "log.hpp"

const int defaulttimeout = -1;

class Epoller
{
public:
    Epoller() : _epfd(-1), _timeout(defaulttimeout)
    {
        _epfd = epoll_create(128);
        if (_epfd < 0)
        {
            LOG(Loglevel::FATAL) << "epoll create fail!";
            exit(EPOLL_CREATE_ERR);
        }
    }

    void AddEvent(int sockfd, uint32_t event)
    {
        struct epoll_event ev;
        ev.data.fd = sockfd;
        ev.events = event;
        int n = epoll_ctl(_epfd, EPOLL_CTL_ADD, sockfd, &ev);
        if (n < 0)
        {
            LOG(Loglevel::ERROR) << "epoll add err, fd: " << sockfd
                                 << ", event: " << event
                                 << ", errno: " << errno << " " << strerror(errno);
        }
    }
    void DelEvent(int sockfd)
    {
        int n = epoll_ctl(_epfd, EPOLL_CTL_DEL, sockfd, nullptr);
        if (n < 0)
        {
            LOG(Loglevel::ERROR) << "epoll del err, fd: " << sockfd
                                 << ", errno: " << errno << " " << strerror(errno);
        }
    }
    void ModEvent(int fd, uint32_t event)
    {
        struct epoll_event ev;
        ev.data.fd = fd;
        ev.events = event;
        int n = epoll_ctl(_epfd, EPOLL_CTL_MOD, fd, &ev);
        if (n < 0)
        {
            LOG(Loglevel::ERROR) << "epoll mod err, fd: " << fd
                                 << ", event: " << event
                                 << ", errno: " << errno << " " << strerror(errno);
        }
    }

    int Wait(struct epoll_event ev[], int maxev)
    {
        int n = epoll_wait(_epfd, ev, maxev, _timeout);
        if (n < 0 && errno != EINTR)
        {
            LOG(Loglevel::ERROR) << "epoll wait err, errno: " << errno << " " << strerror(errno);
        }
        return n;
    }

    void SetTimeout(int timeout) { _timeout = timeout; }

private:
    int _epfd;
    int _timeout;
};
