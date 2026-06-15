#include "../include/http_server.h"
#include "../include/json_serializer.h"
#include <fstream>
#include <sstream>
#include <ctemplate/template.h>

using namespace httplib;

HttpServer::HttpServer(std::shared_ptr<DBManager> db_manager, const std::string& template_dir) 
    : db_manager(db_manager), template_dir(template_dir) {
    registerRoutes();
    handleStaticFiles();
}

void HttpServer::registerRoutes() {
    // 首页
    svr.Get("/", [this](const Request& req, Response& res) {
        std::ifstream file(template_dir + "/index.html");
        std::stringstream buffer;
        buffer << file.rdbuf();
        res.set_content(buffer.str(), "text/html; charset=utf-8");
    });

    // API路由
    svr.Get("/api/movies", [this](const Request& req, Response& res) {
        handleGetMovies(req, res);
    });

    svr.Get("/api/movies/:id", [this](const Request& req, Response& res) {
        handleGetMovieDetail(req, res);
    });

    svr.Get("/api/search", [this](const Request& req, Response& res) {
        handleSearchMovies(req, res);
    });

    svr.Post("/api/ratings", [this](const Request& req, Response& res) {
        handleSaveRating(req, res);
    });

    svr.Get("/api/recommendations", [this](const Request& req, Response& res) {
        handleGetRecommendations(req, res);
    });

    svr.Get("/api/user/ratings", [this](const Request& req, Response& res) {
        handleGetUserRatings(req, res);
    });
}

void HttpServer::handleStaticFiles() {
    // 静态文件处理（CSS/JS/图片）
    svr.set_base_dir("./static");
}

void HttpServer::handleGetMovies(const Request& req, Response& res) {
    try {
        std::string genre = req.get_param_value("genre");
        std::string year = req.get_param_value("year");
        std::string rating = req.get_param_value("rating");
        
        std::vector<Movie> movies;
        if (genre.empty() && year.empty() && rating.empty()) {
            movies = db_manager->getAllMovies();
        } else {
            movies = db_manager->getMoviesByFilter(genre, year, rating);
        }

        std::string json = JsonSerializer::moviesToJson(movies);
        res.set_content(json, "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::handleGetMovieDetail(const Request& req, Response& res) {
    try {
        std::string movie_id = req.path_params.at("id");
        Movie movie = db_manager->getMovieById(movie_id);
        
        std::string json = JsonSerializer::movieToJson(movie);
        res.set_content(json, "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::handleSearchMovies(const Request& req, Response& res) {
    try {
        std::string query = req.get_param_value("q");
        std::vector<Movie> movies = db_manager->searchMovies(query);
        
        std::string json = JsonSerializer::moviesToJson(movies);
        res.set_content(json, "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::handleSaveRating(const Request& req, Response& res) {
    try {
        // 解析JSON请求体
        Json::Value root;
        Json::Reader reader;
        if (!reader.parse(req.body, root)) {
            res.status = 400;
            res.set_content("{\"error\":\"Invalid JSON\"}", "application/json");
            return;
        }

        int user_id = root["user_id"].asInt();
        std::string movie_id = root["movie_id"].asString();
        int rating = root["rating"].asInt();
        std::string review = root["review"].asString();

        bool success = db_manager->saveUserRating(user_id, movie_id, rating, review);
        
        Json::Value response;
        response["success"] = success;
        res.set_content(JsonSerializer::jsonToString(response), "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::handleGetRecommendations(const Request& req, Response& res) {
    try {
        int user_id = std::stoi(req.get_param_value("user_id"));
        int limit = req.has_param("limit") ? std::stoi(req.get_param_value("limit")) : 5;
        
        std::vector<Movie> movies = db_manager->getRecommendations(user_id, limit);
        std::string json = JsonSerializer::moviesToJson(movies);
        
        res.set_content(json, "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::handleGetUserRatings(const Request& req, Response& res) {
    try {
        int user_id = std::stoi(req.get_param_value("user_id"));
        std::vector<UserRating> ratings = db_manager->getUserRatings(user_id);
        
        std::string json = JsonSerializer::userRatingsToJson(ratings);
        res.set_content(json, "application/json; charset=utf-8");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content("{\"error\":\"" + std::string(e.what()) + "\"}", "application/json");
    }
}

void HttpServer::start(const std::string& host, int port) {
    std::cout << "Server starting on http://" << host << ":" << port << std::endl;
    svr.listen(host.c_str(), port);
}