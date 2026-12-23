#include "selectserver.hpp"

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: " << argv[0] << " [port]" << std::endl;
        return 1;
    }
    Enable_Console_Stretage();
    uint16_t port = std::stoi(argv[1]);
    std::shared_ptr<SelectServer> selesvrptr = std::make_shared<SelectServer>(port);
    selesvrptr->Start();
    return 0;
}