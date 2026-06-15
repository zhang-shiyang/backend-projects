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

namespace ns_model
{
    using namespace LogModule;
    using namespace UtilModule;

    // 单题信息
    struct Question
    {
        std::string number; // 编号
        std::string title;  // 标题
        std::string star;   // 难度
        int cpu_limit;      // CPU时间限制
        int mem_limit;      // 内存限制
        std::string desc;   // 描述
        std::string header; // 代码模板
        std::string tail;   // 测试用例
    };

    // MySQL 配置
    const std::string oj_questions = "oj_questions"; // 表名
    const std::string host = "127.0.0.1";            // 主机IP
    const std::string user = "oj_client";            // 用户名
    const std::string passwd = "123456";             // 密码
    const std::string db = "oj";                     // 库名
    const int port = 3306;                           // 端口

    // MySQL数据模型层
    class Model
    {
    public:
        Model() = default;
        ~Model() = default;

        // 执行SQL查询, 返回题目列表
        bool QueryMySql(const std::string &sql, std::vector<Question> *out)
        {
            // 连接数据库
            MYSQL *my = mysql_init(nullptr);
            if (nullptr == mysql_real_connect(my, host.c_str(), user.c_str(), passwd.c_str(), db.c_str(), port, nullptr, 0))
            {
                LOG(LogLevel::FATAL) << "连接数据库失败!";
                return false;
            }

            // 设置编码
            mysql_set_character_set(my, "utf8mb4");
            LOG(LogLevel::INFO) << "连接数据库成功!";

            // 执行SQL语句
            if (0 != mysql_query(my, sql.c_str()))
            {
                LOG(LogLevel::WARNING) << sql << " execute error!";
                return false;
            }

            // 获取结果集
            MYSQL_RES *res = mysql_store_result(my);
            if (res == nullptr)
            {
                LOG(LogLevel::WARNING) << "结果集为空";
                mysql_close(my);
                return false;
            }

            // 解析结果
            int rows = mysql_num_rows(res);
            for (int i = 0; i < rows; i++)
            {
                // 获取一行数据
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

                // 加入结果列表
                out->push_back(q);
            }

            // 释放资源
            mysql_free_result(res);
            mysql_close(my);
            return true;
        }

        // 获取所有题目
        bool GetAllQuestions(std::vector<Question> *out)
        {
            std::string sql = "select * from " + oj_questions;
            return QueryMySql(sql, out);
        }

        // 根据题号获取单题
        bool GetOneQuestion(const std::string &number, Question *q)
        {
            // 拼接SQL：查询指定题号的题目
            std::string sql = "select * from " + oj_questions + " where number='" + number + "'";
            std::vector<Question> result;

            // 执行查询，结果唯一则赋值返回
            if (QueryMySql(sql, &result) && result.size() == 1)
            {
                *q = result[0]; // 查询成功，把题目数据输出
                return true;
            }
            return false;
        }
    };
}
