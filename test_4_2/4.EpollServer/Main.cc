#include "EpollServer.hpp"

// ./epollserver port
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        std::cout << "Usage: " << argv[0] << " port" << std::endl;
        exit(USAGE_ERR);
    }

    uint16_t port = std::stoi(argv[1]);

    // 创建并启动服务器
    std::unique_ptr<EpollServer> svr = std::make_unique<EpollServer>(port);
    svr->Start();

    return 0;
}