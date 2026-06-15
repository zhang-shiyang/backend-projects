#pragma once

// ============================================================================
// MySQL 版题库 Model (备用, 替换 oj_model.hpp 即可切换)
// 职责: 从 oj 数据库 oj_questions 表加载题目
// ============================================================================

#include <iostream>
#include <vector>
#include <string>
#include <mysql/mysql.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_model
{
    using namespace LogModule;
    using namespace UtilModule;

    struct Question
    {
        std::string number;
        std::string title;
        std::string star;
        int cpu_limit;
        int mem_limit;
        std::string desc;
        std::string header;
        std::string tail;
    };

    // 数据库连接配置
    const std::string oj_questions = "oj_questions";
    const std::string host = "127.0.0.1";
    const std::string user = "oj_client";
    const std::string passwd = "123456";
    const std::string db = "oj";
    const int port = 3306;

    class Model
    {
    public:
        Model() = default;
        ~Model() = default;

        // 通用 SQL 查询, 结果填充到 out 列表
        bool QueryMySql(const std::string &sql, std::vector<Question> *out)
        {
            // 步骤1: 连接数据库
            MYSQL *my = mysql_init(nullptr);
            if (nullptr == mysql_real_connect(my, host.c_str(), user.c_str(),
                    passwd.c_str(), db.c_str(), port, nullptr, 0))
            {
                LOG(LogLevel::FATAL) << "连接数据库失败!";
                return false;
            }

            mysql_set_character_set(my, "utf8mb4");

            // 步骤2: 执行 SQL
            if (0 != mysql_query(my, sql.c_str()))
            {
                LOG(LogLevel::WARNING) << sql << " execute error!";
                mysql_close(my);
                return false;
            }

            // 步骤3: 遍历结果集
            MYSQL_RES *res = mysql_store_result(my);
            if (res == nullptr)
            {
                mysql_close(my);
                return false;
            }

            int rows = mysql_num_rows(res);
            for (int i = 0; i < rows; i++)
            {
                MYSQL_ROW row = mysql_fetch_row(res);
                Question q;
                q.number = row[0];
                q.title = row[1];
                q.star = row[2];
                q.desc = row[3];
                q.header = row[4];
                q.tail = row[5];
                q.cpu_limit = atoi(row[6]);
                q.mem_limit = atoi(row[7]);
                out->push_back(q);
            }

            // 步骤4: 释放资源
            mysql_free_result(res);
            mysql_close(my);
            return true;
        }

        bool GetAllQuestions(std::vector<Question> *out)
        {
            std::string sql = "select * from " + oj_questions;
            return QueryMySql(sql, out);
        }

        bool GetOneQuestion(const std::string &number, Question *q)
        {
            std::string sql = "select * from " + oj_questions + " where number='" + number + "'";
            std::vector<Question> result;
            if (QueryMySql(sql, &result) && result.size() == 1)
            {
                *q = result[0];
                return true;
            }
            return false;
        }
    };
}
