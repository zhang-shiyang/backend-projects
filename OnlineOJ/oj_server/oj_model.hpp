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

    // 题目结构体: 单题完整信息
    struct Question
    {
        std::string number; // 题目编号
        std::string title;  // 题目标题
        std::string star;   // 难度
        int cpu_limit;      // CPU时间限制
        int mem_limit;      // 内存限制
        std::string desc;   // 题目描述
        std::string header; // 代码模板
        std::string tail;   // 测试用例
    };

    const std::string questions_list = "./questions/questions.list";
    const std::string questions_path = "./questions/";

    // 数据模型层: 加载、管理、提供题目数据
    class Model
    {
    private:
        std::unordered_map<std::string, Question> questions;

    public:
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }

        // 加载题库配置文件
        bool LoadQuestionList(const std::string &questions_list)
        {
            std::ifstream in(questions_list);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载题库失败, 请检查题库文件";
                return false;
            }

            std::string line; // 出参
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens; // 出参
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

        // 获取全部题目   出参out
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

        // 根据题号获取单题   出参q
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
