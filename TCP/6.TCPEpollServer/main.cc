#include "Reactor.hpp"
#include "Listener.hpp"

using namespace LogModule;

int main(int argc, char *argv[])
{
    Enable_Console_Stretage();
    if (argc != 2)
    {
        std::string proc = argv[0];
        LOG(Loglevel::WARNING) << "Usage: " << proc << " [port]";
        return 1;
    }
    uint16_t port = std::stoi(argv[1]);
    std::shared_ptr<Connection> conn = std::make_shared<Listener>(port);
    std::shared_ptr<Reactor> reac = std::make_shared<Reactor>();
    reac->AddConnection(conn);
    reac->Loop();
    return 0;
}