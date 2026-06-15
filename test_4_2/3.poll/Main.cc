#include "Common.hpp"
#include "PollServer.hpp"

// ./pollserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: " << argv[0] << " port" << std::endl;
        exit(USAGE_ERR);
    }

    // Enable_Console_Log_Strategy();
    uint16_t port = std::stoi(argv[1]);

    // 创建并启动服务器`
    std::unique_ptr<PollServer> svr = std::make_unique<PollServer>(port);
    svr->Start();

    return 0;
}
