#include "../include/db_manager.h"
#include <stdexcept>
#include <sstream>
#include <algorithm>

DBManager::DBManager(const std::string& host, const std::string& user, 
                     const std::string& password, const std::string& database, int port) 
    : host(host), user(user), password(password), database(database), port(port) {
    conn = mysql_init(nullptr);
    if (!initConnection()) {
        throw std::runtime_error("Failed to connect to database");
    }
}

DBManager::~DBManager() {
    if (conn) {
        mysql_close(conn);
    }
}

bool DBManager::initConnection() {
    if (!mysql_real_connect(conn, host.c_str(), user.c_str(), password.c_str(), 
                           database.c_str(), port, nullptr, 0)) {
        return false;
    }
    // 设置字符集
    mysql_set_character_set(conn, "utf8mb4");
    return true;
}

bool DBManager::reconnect() {
    if (conn) {
        mysql_close(conn);
    }
    conn = mysql_init(nullptr);
    return initConnection();
}

std::vector<Movie> DBManager::getAllMovies() {
    std::vector<Movie> movies;
    std::string query = "SELECT m.* FROM movies m ORDER BY m.rating DESC";
    
    if (mysql_query(conn, query.c_str())) {
        throw std::runtime_error("Query failed: " + std::string(mysql_error(conn)));
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        return movies;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        Movie movie;
        movie.id = row[0] ? row[0] : "";
        movie.title = row[1] ? row[1] : "";
        movie.original_title = row[2] ? row[2] : "";
        movie.year = row[3] ? atoi(row[3]) : 0;
        movie.rating = row[4] ? atof(row[4]) : 0.0;
        movie.runtime = row[5] ? atoi(row[5]) : 0;
        movie.plot = row[6] ? row[6] : "";
        movie.poster = row[7] ? row[7] : "";

        // 获取电影类型
        std::string genre_query = "SELECT g.name FROM genres g "
                                 "JOIN movie_genres mg ON g.id = mg.genre_id "
                                 "WHERE mg.movie_id = '" + movie.id + "'";
        if (!mysql_query(conn, genre_query.c_str())) {
            MYSQL_RES* genre_res = mysql_store_result(conn);
            MYSQL_ROW genre_row;
            while ((genre_row = mysql_fetch_row(genre_res))) {
                movie.genres.push_back(genre_row[0] ? genre_row[0] : "");
            }
            mysql_free_result(genre_res);
        }

        // 获取导演
        std::string director_query = "SELECT mc.name FROM movie_crew mc "
                                     "WHERE mc.movie_id = '" + movie.id + "' AND mc.role = 'director'";
        if (!mysql_query(conn, director_query.c_str())) {
            MYSQL_RES* dir_res = mysql_store_result(conn);
            MYSQL_ROW dir_row;
            while ((dir_row = mysql_fetch_row(dir_res))) {
                movie.directors.push_back(dir_row[0] ? dir_row[0] : "");
            }
            mysql_free_result(dir_res);
        }

        // 获取演员
        std::string actor_query = "SELECT mc.name FROM movie_crew mc "
                                  "WHERE mc.movie_id = '" + movie.id + "' AND mc.role = 'actor' LIMIT 4";
        if (!mysql_query(conn, actor_query.c_str())) {
            MYSQL_RES* actor_res = mysql_store_result(conn);
            MYSQL_ROW actor_row;
            while ((actor_row = mysql_fetch_row(actor_res))) {
                movie.actors.push_back(actor_row[0] ? actor_row[0] : "");
            }
            mysql_free_result(actor_res);
        }

        // 获取评分分布
        std::string rating_query = "SELECT rd.rating_1, rd.rating_2, rd.rating_3, rd.rating_4, rd.rating_5, "
                                   "rd.rating_6, rd.rating_7, rd.rating_8, rd.rating_9, rd.rating_10 "
                                   "FROM rating_distribution rd WHERE rd.movie_id = '" + movie.id + "'";
        if (!mysql_query(conn, rating_query.c_str())) {
            MYSQL_RES* rating_res = mysql_store_result(conn);
            MYSQL_ROW rating_row = mysql_fetch_row(rating_res);
            if (rating_row) {
                for (int i = 0; i < 10; ++i) {
                    movie.rating_distribution.push_back(rating_row[i] ? atoi(rating_row[i]) : 0);
                }
            }
            mysql_free_result(rating_res);
        }

        movies.push_back(movie);
    }

    mysql_free_result(res);
    return movies;
}

Movie DBManager::getMovieById(const std::string& movie_id) {
    std::string query = "SELECT m.* FROM movies m WHERE m.id = '" + movie_id + "'";
    if (mysql_query(conn, query.c_str())) {
        throw std::runtime_error("Query failed: " + std::string(mysql_error(conn)));
    }

    MYSQL_RES* res = mysql_store_result(conn);
    MYSQL_ROW row = mysql_fetch_row(res);
    
    Movie movie;
    if (row) {
        movie.id = row[0] ? row[0] : "";
        movie.title = row[1] ? row[1] : "";
        movie.original_title = row[2] ? row[2] : "";
        movie.year = row[3] ? atoi(row[3]) : 0;
        movie.rating = row[4] ? atof(row[4]) : 0.0;
        movie.runtime = row[5] ? atoi(row[5]) : 0;
        movie.plot = row[6] ? row[6] : "";
        movie.poster = row[7] ? row[7] : "";

        // 获取类型、导演、演员、评分分布（同getAllMovies）
        // 类型
        std::string genre_query = "SELECT g.name FROM genres g "
                                 "JOIN movie_genres mg ON g.id = mg.genre_id "
                                 "WHERE mg.movie_id = '" + movie_id + "'";
        if (!mysql_query(conn, genre_query.c_str())) {
            MYSQL_RES* genre_res = mysql_store_result(conn);
            MYSQL_ROW genre_row;
            while ((genre_row = mysql_fetch_row(genre_res))) {
                movie.genres.push_back(genre_row[0] ? genre_row[0] : "");
            }
            mysql_free_result(genre_res);
        }

        // 导演
        std::string director_query = "SELECT mc.name FROM movie_crew mc "
                                     "WHERE mc.movie_id = '" + movie_id + "' AND mc.role = 'director'";
        if (!mysql_query(conn, director_query.c_str())) {
            MYSQL_RES* dir_res = mysql_store_result(conn);
            MYSQL_ROW dir_row;
            while ((dir_row = mysql_fetch_row(dir_res))) {
                movie.directors.push_back(dir_row[0] ? dir_row[0] : "");
            }
            mysql_free_result(dir_res);
        }

        // 演员
        std::string actor_query = "SELECT mc.name FROM movie_crew mc "
                                  "WHERE mc.movie_id = '" + movie_id + "' AND mc.role = 'actor' LIMIT 4";
        if (!mysql_query(conn, actor_query.c_str())) {
            MYSQL_RES* actor_res = mysql_store_result(conn);
            MYSQL_ROW actor_row;
            while ((actor_row = mysql_fetch_row(actor_res))) {
                movie.actors.push_back(actor_row[0] ? actor_row[0] : "");
            }
            mysql_free_result(actor_res);
        }

        // 评分分布
        std::string rating_query = "SELECT rd.rating_1, rd.rating_2, rd.rating_3, rd.rating_4, rd.rating_5, "
                                   "rd.rating_6, rd.rating_7, rd.rating_8, rd.rating_9, rd.rating_10 "
                                   "FROM rating_distribution rd WHERE rd.movie_id = '" + movie_id + "'";
        if (!mysql_query(conn, rating_query.c_str())) {
            MYSQL_RES* rating_res = mysql_store_result(conn);
            MYSQL_ROW rating_row = mysql_fetch_row(rating_res);
            if (rating_row) {
                for (int i = 0; i < 10; ++i) {
                    movie.rating_distribution.push_back(rating_row[i] ? atoi(rating_row[i]) : 0);
                }
            }
            mysql_free_result(rating_res);
        }
    }

    mysql_free_result(res);
    return movie;
}

std::vector<Movie> DBManager::getPopularMovies(int limit) {
    std::string query = "SELECT m.* FROM movies m ORDER BY m.rating DESC LIMIT " + std::to_string(limit);
    if (mysql_query(conn, query.c_str())) {
        throw std::runtime_error("Query failed: " + std::string(mysql_error(conn)));
    }

    MYSQL_RES* res = mysql_store_result(conn);
    MYSQL_ROW row;
    std::vector<Movie> movies;

    while ((row = mysql_fetch_row(res))) {
        Movie movie;
        movie.id = row[0] ? row[0] : "";
        movie.title = row[1] ? row[1] : "";
        movie.original_title = row[2] ? row[2] : "";
        movie.year = row[3] ? atoi(row[3]) : 0;
        movie.rating = row[4] ? atof(row[4]) : 0.0;
        movie.runtime = row[5] ? atoi(row[5]) : 0;
        movie.plot = row[6] ? row[6] : "";
        movie.poster = row[7] ? row[7] : "";

        // 获取类型
        std::string genre_query = "SELECT g.name FROM genres g "
                                 "JOIN movie_genres mg ON g.id = mg.genre_id "
                                 "WHERE mg.movie_id = '" + movie.id + "'";
        if (!mysql_query(conn, genre_query.c_str())) {
            MYSQL_RES* genre_res = mysql_store_result(conn);
            MYSQL_ROW genre_row;
            while ((genre_row = mysql_fetch_row(genre_res))) {
                movie.genres.push_back(genre_row[0] ? genre_row[0] : "");
            }
            mysql_free_result(genre_res);
        }

        movies.push_back(movie);
    }

    mysql_free_result(res);
    return movies;
}

bool DBManager::saveUserRating(int user_id, const std::string& movie_id, int rating, const std::string& review) {
    // 先检查是否已存在评分
    std::string check_query = "SELECT id FROM user_ratings WHERE user_id = " + std::to_string(user_id) + 
                              " AND movie_id = '" + movie_id + "'";
    if (mysql_query(conn, check_query.c_str())) {
        return false;
    }

    MYSQL_RES* check_res = mysql_store_result(conn);
    bool exists = mysql_num_rows(check_res) > 0;
    mysql_free_result(check_res);

    std::string query;
    if (exists) {
        // 更新评分
        query = "UPDATE user_ratings SET rating = " + std::to_string(rating) + 
                ", review = '" + review + "' " +
                "WHERE user_id = " + std::to_string(user_id) + 
                " AND movie_id = '" + movie_id + "'";
    } else {
        // 插入新评分
        query = "INSERT INTO user_ratings (user_id, movie_id, rating, review) VALUES (" + 
                std::to_string(user_id) + ", '" + movie_id + "', " + 
                std::to_string(rating) + ", '" + review + "')";
    }

    if (mysql_query(conn, query.c_str())) {
        return false;
    }

    return true;
}

// 其他方法实现（getMoviesByFilter, searchMovies, getUserRatings等）
// 为简化示例，这里只实现核心方法，其他方法可参考上述模式实现
std::vector<Movie> DBManager::searchMovies(const std::string& query) {
    std::string sql = "SELECT m.* FROM movies m WHERE m.title LIKE '%" + query + "%' OR m.original_title LIKE '%" + query + "%'";
    if (mysql_query(conn, sql.c_str())) {
        throw std::runtime_error("Search failed: " + std::string(mysql_error(conn)));
    }

    MYSQL_RES* res = mysql_store_result(conn);
    MYSQL_ROW row;
    std::vector<Movie> movies;

    while ((row = mysql_fetch_row(res))) {
        Movie movie;
        movie.id = row[0] ? row[0] : "";
        movie.title = row[1] ? row[1] : "";
        movie.original_title = row[2] ? row[2] : "";
        movie.year = row[3] ? atoi(row[3]) : 0;
        movie.rating = row[4] ? atof(row[4]) : 0.0;
        movie.runtime = row[5] ? atoi(row[5]) : 0;
        movie.plot = row[6] ? row[6] : "";
        movie.poster = row[7] ? row[7] : "";
        movies.push_back(movie);
    }

    mysql_free_result(res);
    return movies;
}

std::vector<Movie> DBManager::getRecommendations(int user_id, int limit) {
    // 简单推荐算法：返回评分最高的电影（可根据用户评分历史优化）
    return getPopularMovies(limit);
}