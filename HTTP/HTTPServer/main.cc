#include "Http.hpp"

void Register(HttpRequest &req, HttpResponse &resp)
{
    LOG(Loglevel::DEBUG) << "成功进入注册模块";
    std::string text = "Hello, " + req.Args();
    resp.SetCode(200);
    resp.SetText(text);
    resp.SetHeader("Content-Type", "text/plain");
    resp.SetHeader("Content-Length", std::to_string(text.size()));
}

void Login(HttpRequest &req, HttpResponse &resp)
{
    LOG(Loglevel::DEBUG) << "成功进入登录模块";
    std::string text = "Hello, " + req.Args();
    resp.SetCode(200);
    resp.SetText(text);
    resp.SetHeader("Content-Type", "text/plain");
    resp.SetHeader("Content-Length", std::to_string(text.size()));
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage err!" << std::endl;
        return USAGE_ERR;
    }
    Enable_Console_Stretage();
    uint16_t port = std::stoi(argv[1]);
    std::shared_ptr<Http> Httpptr = std::make_shared<Http>(port);
    Httpptr->RegisterService("/register", Register);
    Httpptr->RegisterService("/login", Login);
    Httpptr->Start();
    return 0;
}