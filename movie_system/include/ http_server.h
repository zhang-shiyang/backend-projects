#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "httplib.h"
#include <string>
#include <memory>
#include "db_manager.h"

class HttpServer {
private:
    httplib::Server svr;
    std::shared_ptr<DBManager> db_manager;
    std::string template_dir;

    // 注册路由
    void registerRoutes();

    // 处理静态文件
    void handleStaticFiles();

    // API处理函数
    void handleGetMovies(const httplib::Request& req, httplib::Response& res);
    void handleGetMovieDetail(const httplib::Request& req, httplib::Response& res);
    void handleSearchMovies(const httplib::Request& req, httplib::Response& res);
    void handleSaveRating(const httplib::Request& req, httplib::Response& res);
    void handleGetRecommendations(const httplib::Request& req, httplib::Response& res);
    void handleGetUserRatings(const httplib::Request& req, httplib::Response& res);

public:
    HttpServer(std::shared_ptr<DBManager> db_manager, const std::string& template_dir = "./templates");
    
    // 启动服务器
    void start(const std::string& host = "0.0.0.0", int port = 8080);
};

#endif // HTTP_SERVER_H