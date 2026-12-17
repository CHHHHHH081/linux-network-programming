#pragma once
#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "Common.hpp"

class InetAddr
{
public:
    // 所有成员都必须显式初始化，否则 InetAddr() 的 _addr/_port 是栈上的不确定值
    InetAddr() : _addr{}, _port(0) {}
    InetAddr(struct sockaddr_in &addr) : _addr{}, _port(0)
    {
        SetAddr(addr);
    }
    InetAddr(const std::string &ip, uint16_t port)
        : _addr{}, _ip(ip), _port(port)
    {
        _addr.sin_family = AF_INET;
        inet_pton(AF_INET, ip.c_str(), &_addr.sin_addr);
        _addr.sin_port = htons(port);
        _addrstring = _ip + ":" + std::to_string(_port);
    }
    InetAddr(uint16_t port)
        : _addr{}, _ip("0.0.0.0"), _port(port)
    {
        _addr.sin_family = AF_INET;
        _addr.sin_addr.s_addr = INADDR_ANY;
        _addr.sin_port = htons(port);
        _addrstring = _ip + ":" + std::to_string(_port);
    }

    // len 用 accept() 返回的真实长度；inet_ntop 第 4 个参数必须是“目标缓冲区大小”，不是 sockaddr_in 大小
    void SetAddr(const struct sockaddr_in &addr, socklen_t len = sizeof(struct sockaddr_in))
    {
        if (len < (socklen_t)sizeof(struct sockaddr_in))
        {
            _ip = "unset";
            _port = 0;
            _addrstring = _ip + ":" + std::to_string(_port);
            return;
        }
        _addr = addr;
        char ipbuffer[INET_ADDRSTRLEN] = {0};
        if (inet_ntop(AF_INET, &_addr.sin_addr, ipbuffer, sizeof(ipbuffer)) == nullptr)
            strncpy(ipbuffer, "0.0.0.0", sizeof(ipbuffer) - 1);
        _ip = ipbuffer;
        _port = ntohs(_addr.sin_port);
        _addrstring = _ip + ":" + std::to_string(_port);
    }
    struct sockaddr *NetAddrPtr() { return CONV(_addr); }
    socklen_t NetAddrlen() { return sizeof(_addr); }
    std::string IP() const { return _ip; }
    uint16_t Port() const { return _port; }
    const struct sockaddr_in &GetAddr() const { return _addr; }
    std::string AddrString() const { return _addrstring; }
    bool operator==(const InetAddr &addr) const { return _addrstring == addr._addrstring; }

private:
    struct sockaddr_in _addr;
    std::string _ip;
    uint16_t _port;
    std::string _addrstring;
};
