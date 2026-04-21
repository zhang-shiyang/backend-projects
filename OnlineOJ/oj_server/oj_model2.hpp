#pragma once

// MySQL版本
#include <iostream>
#include <unordered_map>
#include <fstream>
#include <cassert>
#include <fstream>
#include <vector>
#include <string>
#include <mysql/mysql.h>

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

// model: 主要用来和数据进行交互，对外提供访问数据的接口
namespace ns_model
{
    using namespace LogModule;
    using namespace UtilModule;

    // 单道题的所有信息
    struct Question
    {
        std::string number; // 题目唯一编号
        std::string title;  // 题目标题
        std::string star;   // 难度: 简单/中等/困难
        int cpu_limit;      // 时间限制(S)
        int mem_limit;      // 空间限制(KB)
        std::string desc;   // 题目描述
        std::string header; // 用户编写代码的框架
        std::string tail;   // 测试用例代码(与header拼接运行)
    };

    const std::string oj_questions = "oj_questions"; // 表名
    const std::string host = "127.0.0.1";
    const std::string user = "oj_client";
    const std::string passwd = "123456";
    const std::string db = "oj";
    const int port = 3306;

    class Model
    {
    public:
        Model()
        {
        }
        bool QueryMySql(const std::string &sql, std::vector<Question> *out)
        {
            // 创建mysql句柄
            MYSQL *my = mysql_init(nullptr);
            // 连接数据库
            if (nullptr == mysql_real_connect(my, host.c_str(), user.c_str(), passwd.c_str(), db.c_str(), port, nullptr, 0))
            {
                LOG(LogLevel::FATAL) << "连接数据库失败!";
                return false;
            }
            // 设置该链接的编码格式
            mysql_set_character_set(my, "utf8mb4");
            LOG(LogLevel::INFO) << "连接数据库成功!";

            // 执行sql语句
            if (0 != mysql_query(my, sql.c_str()))
            {
                LOG(LogLevel::WARNING) << sql << " execute error!";
                return false;
            }

            // 提取结果
            MYSQL_RES *res = mysql_store_result(my);
            if (res == nullptr)
            {
                LOG(LogLevel::WARNING) << "结果集为空";
                mysql_close(my);
                return false;
            }

            // 分析结果
            int rows = mysql_num_rows(res);
            int cols = mysql_num_fields(res);
            Question q;
            for (int i = 0; i < rows; i++)
            {
                MYSQL_ROW row = mysql_fetch_row(res);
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

            // 释放结果空间
            mysql_free_result(res);

            // 关闭mysql连接
            mysql_close(my);
            return true;
        }

        bool GetAllQuestions(std::vector<Question> *out)
        {
            std::string sql = "select * from ";
            sql += oj_questions;
            return QueryMySql(sql, out);
        }

        bool GetOneQuestion(const std::string &number, Question *q)
        {
            bool res = false;
            std::string sql = "select * from ";
            sql += oj_questions;
            sql += " where number='";
            sql += number;
            sql += "'";
            std::vector<Question> result;
            if (QueryMySql(sql, &result))
            {
                if (result.size() == 1)
                {
                    *q = result[0];
                    res = true;
                }
            }
            return res;
        }
        ~Model()
        {
        }
    };
}
