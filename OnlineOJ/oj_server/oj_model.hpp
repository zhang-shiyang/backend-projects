#pragma once

// 文件版本
#include <iostream>
#include <unordered_map>
#include <fstream>
#include <cassert>
#include<fstream>
#include<vector>
#include<string>

#include "../comm/Log.hpp"
#include "../comm/Util.hpp"

// model: 主要用来和数据进行交互，对外提供访问数据的接口
namespace ModelModule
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

    // 题库配置文件路径
    const std::string questions_list = "./questions/questions.list";
    // 题目详情存放根目录
    const std::string questions_path = "./questions/";

    // 负责加载和提供题目数据
    class Model
    {
    private:
        // 哈希表: 题号->题目完整信息
        std::unordered_map<std::string, Question> questions;

    public:
        // 构造: 加载题库
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }

        // 从配置文件加载所有题目到内存
        bool LoadQuestionList(const std::string &questions_list)
        {
            std::ifstream in(questions_list); // 读取文件
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载题库失败, 请检查是否存在题库文件" << "\n";
                return false;
            }

            std::string line; // 出参
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens; // 出参
                StringUtil::SplitString(line, &tokens, " ");
                // 格式: 编号 标题 难度 时间 空间
                if (tokens.size() != 5)
                {
                    LOG(LogLevel::WARNING) << "加载部分题目失败, 请检查文件格式" << "\n";
                    continue;
                }

                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = atoi(tokens[3].c_str());
                q.mem_limit = atoi(tokens[4].c_str());

                // 拼接题目详情文件路径
                std::string path = questions_path;
                path += q.number;
                path += "/";

                // 读取题目描述、代码框架、测试用例
                FileUtil::ReadFile(path + "desc.txt", &(q.desc), true);
                FileUtil::ReadFile(path + "header.hpp", &(q.header), true);
                FileUtil::ReadFile(path + "tail.hpp", &(q.tail), true);

                // 加入哈希表管理
                questions.insert({q.number, q});
            }
            LOG(LogLevel::INFO) << "加载题库...成功！" << "\n";
            in.close();

            return true;
        }

        // 获取所有题目列表  out: 出参
        bool GetAllQuestions(std::vector<Question>* out)
        {
            if(questions.size()==0)
            {
                LOG(LogLevel::ERROR) << "用户获取题库失败" << "\n";
                return false;
            }
            for(const auto& q :questions)
            {
                out->push_back(q.second);
            }

            return true;
        }

        // 根据编号获取单题详情 q: 出参
        bool GetOneQuestion(const std::string& number,Question* q)
        {
            const auto& iter = questions.find(number);
            if(iter==questions.end())
            {
                LOG(LogLevel::ERROR) << "用户获取题目失败, 题目编号: " << number << "\n";
                return false;
            }
            (*q) = iter->second;
            return true;
        }

        ~Model()
        {
        }
    };
}
