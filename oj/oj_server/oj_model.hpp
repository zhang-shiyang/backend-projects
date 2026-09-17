#pragma once

// 文件版本
#include <iostream>
#include <unordered_map>
#include <fstream>
#include <cassert>
#include <fstream>
#include <vector>
#include <string>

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

    const std::string questions_list = "./questions/questions.list"; // 题目列表配置文件路径
    const std::string questions_path = "./questions/";  // 所有题目所在的根目录

    // 数据模型层: 加载、管理、提供题目数据
    class Model
    {
    private:
        // 题号 -> 题目信息
        std::unordered_map<std::string, Question> questions;

    public:
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }

        // 加载题目列表文件
        bool LoadQuestionList(const std::string &questions_list)
        {
            std::ifstream in(questions_list);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载题库失败, 请检查题库文件";
                return false;
            }

            std::string line;
            while (std::getline(in, line)) // 按行读取
            {
                std::vector<std::string> tokens; // 字符串数组,存放分割内容
                StringUtil::SplitString(line, &tokens, " ");
                if (tokens.size() != 5)
                {
                    LOG(LogLevel::WARNING) << "加载题目格式错误";
                    continue;
                }

                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = atoi(tokens[3].c_str());
                q.mem_limit = atoi(tokens[4].c_str());

                std::string path = questions_path + q.number + "/";
                FileUtil::ReadFile(path + "desc.txt", &q.desc, true);
                FileUtil::ReadFile(path + "header.cpp", &q.header, true);
                FileUtil::ReadFile(path + "tail.cpp", &q.tail, true);

                questions[q.number] = q;
            }

            LOG(LogLevel::INFO) << "加载题库成功";
            in.close();
            return true;
        }

        // 获取全部题目
        bool GetAllQuestions(std::vector<Question> *out)
        {
            if (questions.empty())
            {
                LOG(LogLevel::ERROR) << "获取题库失败";
                return false;
            }
            for (const auto &kv : questions)
            {
                out->push_back(kv.second);
            }

            return true;
        }

        // 根据题号获取单题
        bool GetOneQuestion(const std::string &number, Question *q)
        {
            auto it = questions.find(number);
            if (it == questions.end())
            {
                LOG(LogLevel::ERROR) << "题目不存在: " << number;
                return false;
            }

            (*q) = it->second;
            return true;
        }

        ~Model() {}
    };
}
