#include "../include/db_manager.h"
#include "../include/http_server.h"
#include <iostream>
#include <csignal>
#include <boost/property_tree/ini_parser.hpp>
#include <boost/property_tree/ptree.hpp>

using namespace boost::property_tree;

// 全局服务器指针
std::unique_ptr<HttpServer> g_server;

// 信号处理函数
void signalHandler(int signum) {
    std::cout << "\nStopping server..." << std::endl;
    exit(signum);
}

int main(int argc, char* argv[]) {
    try {
        // 加载配置文件
        ptree config;
        read_ini("config.ini", config);

        std::string db_host = config.get<std::string>("database.host");
        std::string db_user = config.get<std::string>("database.user");
        std::string db_pass = config.get<std::string>("database.password");
        std::string db_name = config.get<std::string>("database.name");
        int db_port = config.get<int>("database.port");

        std::string server_host = config.get<std::string>("server.host");
        int server_port = config.get<int>("server.port");

        // 创建数据库管理器
        auto db_manager = std::make_shared<DBManager>(db_host, db_user, db_pass, db_name, db_port);
        
        // 创建HTTP服务器
        g_server = std::make_unique<HttpServer>(db_manager, "./templates");

        // 注册信号处理
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);

        // 启动服务器
        g_server->start(server_host, server_port);

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}