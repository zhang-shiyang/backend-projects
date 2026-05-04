#pragma once

#include<iostream>
#include<string>
#include<fstream>
#include<unordered_map>
#include"Log.hpp"
#include"InetAddr.hpp"

const std::string defaultdict = "./dictionary.txt";
const std::string sep = ": ";

using namespace LogModule;

// 翻译字典类: 加载文件+单词翻译
class Dict
{
public:
    Dict(const std::string& path=defaultdict)
    :_dict_path(path)
    {}

    // 加载字典文件
    bool LoadDict()
    {
        std::ifstream in(_dict_path);
        if(!in.is_open())
        {
            LOG(LogLevel::DEBUG) << "打开字典失败: " << _dict_path;
            return false;
        }

        std::string line; // 出参
        while(std::getline(in,line)) // 一行一行读取
        {
            auto pos = line.find(sep);
            if(pos==std::string::npos)
            {
                LOG(LogLevel::WARNING) << "解析失败: " << line;
                continue;
            }

            std::string english = line.substr(0, pos);
            std::string chinese = line.substr(pos + sep.size());
            if(english.empty()||chinese.empty())
            {
                LOG(LogLevel::WARNING) << "无效内容: " << line;
                continue;
            }

            _dict[english] = chinese;
            LOG(LogLevel::DEBUG) << "加载: " << line;
        }

        in.close();
        return true;
    }

    // 翻译单词
    std::string Translate(const std::string& word,InetAddr& client)
    {
        auto it = _dict.find(word);
        if(it==_dict.end())
        {
            LOG(LogLevel::DEBUG) << "进入到了翻译模块, [" << client.Ip() << ":" << client.Port() << "]# " << word << "->None";
            return "None";
        }
        
        LOG(LogLevel::DEBUG) << "进入到了翻译模块, [" << client.Ip() << ":" << client.Port() << "]# " << word << "->" << it->second;
        return it->second;
    }

    ~Dict()
    {}

private:
    std::string _dict_path; // 字典文件路径
    std::unordered_map<std::string, std::string> _dict; // 英汉对照词典
};
