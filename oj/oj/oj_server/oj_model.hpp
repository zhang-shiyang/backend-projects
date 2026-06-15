#pragma once

// ============================================================================
// 文件版题库 Model
// 职责: 从 questions/questions.list 加载题目索引,
//       再读取每题目录下的 desc.txt / header.cpp / tail.cpp
// 使用: oj_control.hpp 中 #include "oj_model.hpp"
// ============================================================================

#include <iostream>
#include <unordered_map>
#include <fstream>
#include <cassert>
#include <vector>
#include <string>

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

namespace ns_model
{
    using namespace LogModule;
    using namespace UtilModule;

    // 单道题目的完整信息
    struct Question
    {
        std::string number; // 题号
        std::string title;  // 标题
        std::string star;   // 难度(简单/中等/困难)
        int cpu_limit;      // CPU 时间限制(秒)
        int mem_limit;      // 内存限制(KB)
        std::string desc;   // 题目描述(desc.txt)
        std::string header; // 代码模板(header.cpp, 展示给用户)
        std::string tail;   // 测试驱动(tail.cpp, 含 main 和测试用例, 判题时拼接)
    };

    const std::string questions_list = "./questions/questions.list"; // 题目索引文件
    const std::string questions_path = "./questions/";               // 题目详情根目录

    // 数据模型层: 启动时加载全部题目到内存哈希表
    class Model
    {
    private:
        std::unordered_map<std::string, Question> questions; // key=题号

    public:
        // 构造时自动加载题库, 失败则 assert 终止
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }

        // 解析 questions.list, 逐题读取详情文件
        // 每行格式: 题号 标题 难度 cpu_limit mem_limit
        bool LoadQuestionList(const std::string &questions_list)
        {
            std::ifstream in(questions_list);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载题库失败, 请检查题库文件";
                return false;
            }

            std::string line;
            while (std::getline(in, line))
            {
                // 1. 按空格分割一行
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, " ");
                if (tokens.size() != 5)
                {
                    LOG(LogLevel::WARNING) << "加载题目格式错误";
                    continue;
                }

                // 2. 填充基本信息
                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = atoi(tokens[3].c_str());
                q.mem_limit = atoi(tokens[4].c_str());

                // 3. 读取该题目录下的三个文件
                std::string path = questions_path + q.number + "/";
                FileUtil::ReadFile(path + "desc.txt", &q.desc, true);
                FileUtil::ReadFile(path + "header.cpp", &q.header, true);
                FileUtil::ReadFile(path + "tail.cpp", &q.tail, true);

                // 4. 存入哈希表
                questions[q.number] = q;
            }

            LOG(LogLevel::INFO) << "加载题库成功";
            in.close();
            return true;
        }

        // 获取全部题目(供题目列表页使用)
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

        // 按题号查询单题(供详情页和判题使用)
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
