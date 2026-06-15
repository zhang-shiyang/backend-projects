#ifndef JSON_SERIALIZER_H
#define JSON_SERIALIZER_H

#include <jsoncpp/json/json.h>
#include <string>
#include <vector>
#include "db_manager.h"

class JsonSerializer {
public:
    // 将单个电影转换为JSON
    static std::string movieToJson(const Movie& movie);
    
    // 将电影列表转换为JSON
    static std::string moviesToJson(const std::vector<Movie>& movies);
    
    // 将用户评分转换为JSON
    static std::string userRatingsToJson(const std::vector<UserRating>& ratings);
    
    // JSON对象转字符串
    static std::string jsonToString(const Json::Value& root);
    
    // 字符串转JSON对象
    static Json::Value stringToJson(const std::string& json_str);
};

#endif // JSON_SERIALIZER_H