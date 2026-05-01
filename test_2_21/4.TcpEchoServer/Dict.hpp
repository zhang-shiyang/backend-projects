#pragma once

#include <iostream>
#include <string>
#include <unordered_map>
#include "Log.hpp"
#include "InetAddr.hpp"

const std::string defaultdict = "./dictionary.txt"; // 默认字典路径
const std::string sep = ": ";                       // 中英文分隔符

using namespace LogModule;

class Dict // 字典翻译类
{
public:
    // 初始化字典路径
    Dict(const std::string &path = defaultdict)
        : _dict_path(path)
    {
    }

    // 加载字典文件
    bool LoadDict()
    {
        std::ifstream in(_dict_path);
        if (!in.is_open()) // 文件打开失败
        {
            LOG(LogLevel::DEBUG) << "打开字典: " << _dict_path << " 错误";
            return false;
        }
        std::string line;
        while (std::getline(in, line)) // 逐行读取字典文件
        {
            // 解析 "apple: 苹果"
            auto pos = line.find(sep);
            if (pos == std::string::npos) // 无分隔符，解析失败
            {
                LOG(LogLevel::WARNING) << "解析: " << line << " 失败";
                continue;
            }
            // 截取中英文内容
            std::string english = line.substr(0, pos);
            std::string chinese = line.substr(pos + sep.size());
            if (english.empty() || chinese.empty()) // 内容为空，跳过
            {
                LOG(LogLevel::WARNING) << "没有有效内容: " << line;
                continue;
            }

            _dict.insert(std::make_pair(english, chinese)); // 插入英中映射
            LOG(LogLevel::DEBUG) << "加载: " << line;
        }

        in.close(); // 关闭文件流
        return true;
    }

    // 英文转中文翻译
    std::string Translate(const std::string &word, InetAddr &client)
    {
        auto iter = _dict.find(word); // 哈希表查找单词
        if (iter == _dict.end())      // 未找到单词
        {
            LOG(LogLevel::DEBUG) << "进入到了翻译模块, [" << client.Ip() << " : " << client.Port() << "]# " << word << "->None";
            return "None";
        }
        // 找到单词，返回中文译文
        LOG(LogLevel::DEBUG) << "进入到了翻译模块, [" << client.Ip() << " : " << client.Port() << "]# " << word << "->" << iter->second;
        return iter->second;
    }

    ~Dict()
    {
    }

private:
    std::string _dict_path;                             // 字典文件路径
    std::unordered_map<std::string, std::string> _dict; // 英中映射字典(哈希表)
};
