#ifndef DB_MANAGER_H
#define DB_MANAGER_H

#include <mysql/mysql.h>
#include <string>
#include <vector>
#include <map>
#include <memory>

// 电影结构体
struct Movie {
    std::string id;
    std::string title;
    std::string original_title;
    int year;
    float rating;
    int runtime;
    std::string plot;
    std::string poster;
    std::vector<std::string> genres;
    std::vector<std::string> directors;
    std::vector<std::string> actors;
    std::vector<int> rating_distribution;
};

// 用户评分结构体
struct UserRating {
    int user_id;
    std::string movie_id;
    int rating;
    std::string review;
    std::string rating_date;
};

class DBManager {
private:
    MYSQL* conn;
    std::string host;
    std::string user;
    std::string password;
    std::string database;
    int port;

    // 初始化数据库连接
    bool initConnection();

public:
    DBManager(const std::string& host, const std::string& user, 
              const std::string& password, const std::string& database, int port = 3306);
    ~DBManager();

    // 重新连接数据库
    bool reconnect();

    // 获取所有电影
    std::vector<Movie> getAllMovies();

    // 根据ID获取电影详情
    Movie getMovieById(const std::string& movie_id);

    // 根据条件筛选电影
    std::vector<Movie> getMoviesByFilter(const std::string& genre, const std::string& year, const std::string& rating);

    // 搜索电影
    std::vector<Movie> searchMovies(const std::string& query);

    // 获取热门电影
    std::vector<Movie> getPopularMovies(int limit = 5);

    // 获取用户评分
    std::vector<UserRating> getUserRatings(int user_id);

    // 添加/更新用户评分
    bool saveUserRating(int user_id, const std::string& movie_id, int rating, const std::string& review = "");

    // 获取用户评分统计
    std::map<std::string, std::string> getUserRatingStats(int user_id);

    // 获取推荐电影
    std::vector<Movie> getRecommendations(int user_id, int limit = 5);
};

#endif // DB_MANAGER_H