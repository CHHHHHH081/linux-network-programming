#pragma once

#include "Socket.hpp"
#include <poll.h>
#include <memory>
#include <unistd.h>
#include <sys/epoll.h>
#include <string>

using namespace SocketModule;

class EpollServer
{
    const static int defaultfd = -1;
    const static int size = 64;

public:
    EpollServer(uint16_t port)
        : _listensock(std::make_unique<TCPSocket>()), _isrunning(false)
    {
        _listensock->BuildTCPSocketMethod(port);
        // 创建epoll
        _epfd = epoll_create(256);
        if (_epfd < 0)
        {
            LOG(Loglevel::FATAL) << "epoll create err";
            exit(EPOLL_CREATE_ERR);
        }
        LOG(Loglevel::INFO) << "epoll_create success: " << _epfd;
        // 将_listensockfd加入epoll红黑树中, 关心读事件
        struct epoll_event event;
        event.events = EPOLLIN;
        event.data.fd = _listensock->Fd();
        int n = epoll_ctl(_epfd, EPOLL_CTL_ADD, _listensock->Fd(), &event);
        if (n < 0)
        {
            LOG(Loglevel::FATAL) << "add listensockfd err";
            exit(EPOLL_ADD_ERR);
        }
    }

    void Start()
    {
        _isrunning = true;
        while (_isrunning)
        {
            int timeout = -1;
            int n = epoll_wait(_epfd, _events, size, timeout);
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
                Dispatcher(n);
                break;
            }
        }
        _isrunning = false;
    }

    void Dispatcher(int recvnum)
    {
        for (int i = 0; i < recvnum; i++)
        {
            int sockfd = _events[i].data.fd;
            uint32_t revent = _events[i].events;
            if (revent & EPOLLIN)
            {
                if (sockfd == _listensock->Fd())
                    Accepter();
                else
                    Receiver(sockfd);
            }
        }
    }

    // 如果是Accepter, 那就不需要传参了，直接用_listensock调用Accept方法即可
    void Accepter()
    {
        InetAddr client;
        int fd = _listensock->AcceptOrDie(&client);
        if (fd >= 0)
        {
            LOG(Loglevel::INFO) << "accept success, client: " << client.AddrString();
            // fd为用于IO的fd, 放入epoll红黑树中,关心读事件
            struct epoll_event events;
            events.data.fd = fd;
            events.events = EPOLLIN;
            int n = epoll_ctl(_epfd, EPOLL_CTL_ADD, fd, &events);
            if (n < 0)
            {
                LOG(Loglevel::WARNING) << "epoll add iofd err";
            }
            else
            {
                LOG(Loglevel::WARNING) << "epoll add iofd success";
            }
        }
    }

    // Receiver需要一个fd参数
    void Receiver(int sockfd)
    {
        // 读事件就绪
        char buf[1024];
        ssize_t n = recv(sockfd, buf, sizeof(buf) - 1, 0);
        if (n > 0)
        {
            buf[n] = 0;
            std::cout << "client says # " << buf << std::endl;
        }
        else if (n == 0)
        {
            // 客户端退出,由于epoll_ctl只能处理正常节点,需要先用epoll_ctl删除对应节点,再close
            LOG(Loglevel::INFO) << "client quit...";
            int m = epoll_ctl(_epfd, EPOLL_CTL_DEL, sockfd, nullptr);
            if (m < 0)
            {
                LOG(Loglevel::ERROR) << "epoll del iofd err";
                return;
            }
            close(sockfd);
        }
        else
        {
            LOG(Loglevel::ERROR) << "recv error";
            int m = epoll_ctl(_epfd, EPOLL_CTL_DEL, sockfd, nullptr);
            if (m < 0)
            {
                LOG(Loglevel::ERROR) << "epoll del iofd err";
                return;
            }
            close(sockfd);
        }
    }
    ~EpollServer()
    {
        _listensock->Close();
        close(_epfd);
    }

private:
    std::unique_ptr<Socket> _listensock;
    int _epfd;
    struct epoll_event _events[size];
    bool _isrunning;
};
