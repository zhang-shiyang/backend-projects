#include "../include/json_serializer.h"

std::string JsonSerializer::movieToJson(const Movie& movie) {
    Json::Value root;
    root["id"] = movie.id;
    root["title"] = movie.title;
    root["original_title"] = movie.original_title;
    root["year"] = movie.year;
    root["rating"] = movie.rating;
    root["runtime"] = movie.runtime;
    root["plot"] = movie.plot;
    root["poster"] = movie.poster;

    // 类型
    for (const auto& genre : movie.genres) {
        root["genres"].append(genre);
    }

    // 导演
    for (const auto& director : movie.directors) {
        root["directors"].append(director);
    }

    // 演员
    for (const auto& actor : movie.actors) {
        root["actors"].append(actor);
    }

    // 评分分布
    for (int score : movie.rating_distribution) {
        root["rating_distribution"].append(score);
    }

    return jsonToString(root);
}

std::string JsonSerializer::moviesToJson(const std::vector<Movie>& movies) {
    Json::Value root;
    for (const auto& movie : movies) {
        Json::Value movie_json;
        movie_json["id"] = movie.id;
        movie_json["title"] = movie.title;
        movie_json["original_title"] = movie.original_title;
        movie_json["year"] = movie.year;
        movie_json["rating"] = movie.rating;
        movie_json["runtime"] = movie.runtime;
        movie_json["plot"] = movie.plot;
        movie_json["poster"] = movie.poster;

        for (const auto& genre : movie.genres) {
            movie_json["genres"].append(genre);
        }

        root.append(movie_json);
    }

    return jsonToString(root);
}

std::string JsonSerializer::userRatingsToJson(const std::vector<UserRating>& ratings) {
    Json::Value root;
    for (const auto& rating : ratings) {
        Json::Value rating_json;
        rating_json["user_id"] = rating.user_id;
        rating_json["movie_id"] = rating.movie_id;
        rating_json["rating"] = rating.rating;
        rating_json["review"] = rating.review;
        rating_json["rating_date"] = rating.rating_date;
        root.append(rating_json);
    }

    return jsonToString(root);
}

std::string JsonSerializer::jsonToString(const Json::Value& root) {
    Json::StreamWriterBuilder builder;
    builder["emitUTF8"] = true;
    return Json::writeString(builder, root);
}

Json::Value JsonSerializer::stringToJson(const std::string& json_str) {
    Json::Value root;
    Json::Reader reader;
    reader.parse(json_str, root);
    return root;
}