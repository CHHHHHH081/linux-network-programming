#pragma once
#include "TCPServer.hpp"
#include "log.hpp"
#include "Util.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <fstream>
#include <string>
#include <unordered_map>

using namespace LogModule;

const std::string gspace = " ";
const std::string glinespace = "\r\n";
const std::string glinesep = ": ";
const std::string emptyline = "\r\n\r\n";
const std::string webroot = "./wwwroot";
const std::string homepage = "index.html";
const std::string errpage = "errpage.html";

class HttpRequest;
class HttpResponse;

using http_func_t = std::function<void(HttpRequest &, HttpResponse &)>;

class HttpRequest
{
public:
    HttpRequest()
        : _is_interact(false)
    {
    }
    std::string Serialize()
    {
        std::string ret;
        ret = _method + gspace + _uri + gspace + _version + glinespace;
        for (auto kv : _headers)
        {
            ret += (kv.first + glinesep + kv.second + glinespace);
        }
        ret += (glinespace + _text);
        return ret;
    }

    void ParseReq(std::string reqline)
    {
        std::stringstream ss(reqline);
        ss >> _method >> _uri >> _version;
    }

    bool DeSerialize(std::string &reqstr)
    {
        std::string res;
        bool stat = Util::ReadOneline(reqstr, &res, glinespace);
        LOG(Loglevel::DEBUG) << reqstr;
        ParseReq(res);
        if (_uri == "/")
            _uri = webroot + _uri + homepage;
        else
            _uri = webroot + _uri;
        LOG(Loglevel::DEBUG) << "_method: " << _method;
        LOG(Loglevel::DEBUG) << "_uri: " << _uri;
        LOG(Loglevel::DEBUG) << "_version: " << _version;
        //_uri已经拿到了, 找问号, 判断其是否可交互
        const std::string temp = "?";
        auto pos = _uri.find(temp);
        if (pos == std::string::npos)
            return true;
        _is_interact = true;
        _args = _uri.substr(pos + temp.size());
        return true;
    }
    std::string URI() { return _uri; }
    std::string Args() { return _args; }
    bool IsInteract() { return _is_interact; }
    ~HttpRequest()
    {
    }

private:
    std::string _method;
    std::string _uri;
    std::string _version;
    std::unordered_map<std::string, std::string> _headers;
    std::string _text;
    std::string _args;
    bool _is_interact;
};

class HttpResponse
{
public:
    HttpResponse()
        : _version("HTTP/1.1"), _code(200), _desc("OK")
    {
        _type_table.insert(std::make_pair(".html", "text/html; charset=utf-8"));
        _type_table.insert(std::make_pair(".txt", "text/plain"));
        _type_table.insert(std::make_pair(".htm", "text/html"));
        _type_table.insert(std::make_pair(".png", "image/png"));
        _type_table.insert(std::make_pair(".jpg", "image/jpeg"));
        _type_table.insert(std::make_pair(".json", "application/json"));
    }
    std::string Serialize()
    {
        std::string ret;
        ret = _version + gspace + std::to_string(_code) + gspace + _desc + glinespace;
        for (auto kv : _headers)
        {
            ret += (kv.first + glinesep + kv.second + glinespace);
        }
        ret += (glinespace + _text);
        return ret;
    }
    // bool DeSerialize()
    // {
    // }

    void SetCode(int code)
    {
        _code = code;
        switch (code)
        {
        case 200:
            _desc = "OK";
            break;
        case 301:
            _desc = "Moved Permanently";
            break;
        case 302:
            _desc = "Found";
            break;
        case 303:
            _desc = "See Other";
            break;
        case 307:
            _desc = "Temporary Redirect";
            break;
        case 308:
            _desc = "Permanent Redirect";
            break;
        case 404:
            _desc = "Not Found";
            break;
        case 500:
            _desc = "Server Error";
            break;
        default:
            _desc = "Other Error";
            break;
        }
    }

    void SetHeader(std::string key, std::string value)
    {
        if (_headers.find(key) == _headers.end())
            _headers.insert(std::make_pair(key, value));
    }

    void SetContentLength()
    {
        unsigned long long len = Util::GetFileSize(_targetfile);
        SetHeader("Content-Length", std::to_string(len));
    }

    void SetContentType()
    {
        std::string type;
        size_t pos = _targetfile.find_last_of('.');
        if (pos == std::string::npos)
        {
            type = _type_table[".txt"];
        }
        std::string suffix = _targetfile.substr(pos);
        auto it = _type_table.find(suffix);
        if (it == _type_table.end())
            type = _type_table[".txt"];
        else
            type = it->second;
        SetHeader("Content-Type", type);
        // std::cout << "#########################################################" << std::endl;
        // LOG(Loglevel::DEBUG) << "SUFFIX: " << suffix;
        // LOG(Loglevel::DEBUG) << "TYPE: " << type;
    }

    void SetText(std::string text)
    {
        _text = text;
    }

    bool SetTargetFile(const std::string targetfile) // 即URI
    {
        _targetfile = targetfile;
        return true;
    }

    bool MakeResponse()
    {
        _version = "HTTP/1.1"; // 关键：任何分支都必须先给出协议版本
        if (_targetfile == "./wwwroot/favicon.ico")
        {
            LOG(Loglevel::DEBUG) << "忽略请求: ./wwwroot/favicon.ico";
            SetCode(204);
            SetHeader("Content-Length", "0");
            return true;
        }
        if (_targetfile == "./wwwroot/redir_test")
        {
            SetCode(302);
            SetHeader("Location", "https://www.qq.com/");
            SetHeader("Content-Length", "0");
            _text.clear();
            return true;
        }
        bool res = Util::ReadContentFile(_targetfile, _text);
        if (!res)
        {
            SetCode(302);
            SetHeader("Location", "http://124.220.63.181:8081/errpage.html");
            SetHeader("Content-Length", "0");
            _text.clear();
            return true;
        }
        SetCode(200);
        SetContentLength();
        SetContentType();
        return true;
    }
    ~HttpResponse()
    {
    }

    // private:
    std::string _version;
    int _code;
    std::string _desc;
    std::unordered_map<std::string, std::string> _headers;
    std::string _targetfile;
    std::string _text;
    std::unordered_map<std::string, std::string> _type_table;
};

class Http
{
public:
    Http(uint16_t port)
        : tcpsvrptr(std::make_shared<TCPServer>(port))
    {
    }
    void HandlerRequest(std::shared_ptr<Socket> &sock, InetAddr &client)
    {
        std::string reqstr;
        int n = sock->Recv(&reqstr);
        if (n > 0)
        {
            std::cout << reqstr << std::endl;
            HttpRequest req;
            req.DeSerialize(reqstr);
            HttpResponse resp;
            if (req.IsInteract())
            {
                // _uri: ./wwwroot/login
                if (_route.find(req.URI()) == _route.end())
                {
                    // SetCode(302)
                }
                else
                {
                    _route[req.URI()](req, resp);
                    std::string response_str = resp.Serialize();
                    sock->Send(response_str);
                }
            }
            else
            {
                resp.SetTargetFile(req.URI());
                if (resp.MakeResponse())
                {
                    std::string response_str = resp.Serialize();
                    sock->Send(response_str);
                }
            }
            // resp.SetTargetFile(req.URI());
            // resp.MakeResponse();
            // std::string ret = resp.Serialize();
            // // std::cout << ret << std::endl;
            // sock->Send(ret);
#ifdef DEBUG
#define DEBUG
            std::cout
                << reqstr << std::endl;
            // 先直接构建完整应答调试
            HttpResponse resp;
            resp._version = "HTTP/1.1";
            resp._code = 200;
            resp._desc = "OK";
            resp._text = "<!DOCTYPE html>\n<html>\n<head>\n    <title>Hello World</title>\n    <style>\n        body { background-color: white; }\n    </style>\n</head>\n<body>\n    <h1>Hello, World!</h1>\n</body>\n</html>";
            std::string ret = resp.Serialize();
            sock->Send(ret);
#endif
        }
    }
    void Start()
    {
        tcpsvrptr->Run([this](std::shared_ptr<Socket> &sock, InetAddr &client)
                       { this->HandlerRequest(sock, client); });
    }
    void RegisterService(std::string service_name, http_func_t func)
    {
        std::string key = webroot + service_name; // ./wwwroot/login
        auto iter = _route.find(key);
        if (iter == _route.end())
            _route.insert(std::make_pair(key, func));
    }
    ~Http()
    {
    }

private:
    std::shared_ptr<TCPServer> tcpsvrptr;
    std::unordered_map<std::string, http_func_t> _route; // 方法路由
};
