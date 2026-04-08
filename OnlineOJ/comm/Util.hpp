#pragma once

#include <iostream>
#include <string>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <boost/algorithm/string.hpp>

const std::string temp_path = "./temp/";
namespace UtilModule
{
    class TimeUtil
    {
    public:
        // 获取当前秒时间戳字符串
        static std::string GetTimeStamp()
        {
            struct timeval _time; // 出参
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec);
        }

        // 获取当前毫秒时间戳字符串
        static std::string GetTimeMs()
        {
            struct timeval _time;
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec * 1000 + _time.tv_usec / 1000);
        }
    };

    class PathUtil
    {
    public:
        // 传入文件名和后缀, 返回添加了后缀的完整文件名
        static std::string AddSuffix(const std::string &file_name, const std::string &suffix)
        {
            std::string path_name = temp_path;
            path_name += file_name;
            path_name += suffix;
            return path_name;
        }

        // 编译时需要的临时文件
        // 构建源文件的路径+后缀
        static std::string Src(const std::string &file_name)
        {
            return AddSuffix(file_name, ".cpp");
        }

        // 构建可执行程序的路径+后缀
        static std::string Exe(const std::string &file_name)
        {
            return AddSuffix(file_name, ".exe");
        }

        // 构建编译错误文件的路径+后缀
        static std::string CompileError(const std::string &file_name)
        {
            return AddSuffix(file_name, ".compile_error");
        }

        // 运行时需要的临时文件
        // 标准输入文件的路径+后缀
        static std::string Stdin(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdin");
        }

        static std::string Stdout(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdout");
        }

        static std::string Stderr(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stderr");
        }
    };

    class FileUtil
    {
    public:
        // 判断文件是否存在
        static bool IsFileExists(const std::string &path_name)
        {
            struct stat st; // 出参
            // stat: 获取文件信息
            if (stat(path_name.c_str(), &st) == 0)
            {
                return true;
            }

            return false;
        }

        // 生成唯一文件名(原子性+毫秒级时间戳)
        static std::string UniqFileName()
        {
            // 原子性递增
            static std::atomic_uint id(0);
            id++;
            std::string uniq_id = std::to_string(id);
            std::string ms = TimeUtil::GetTimeMs();
            return ms + "_" + uniq_id;
        }

        // 写入文件  target: 带路径的目标文件
        static bool WriteFile(const std::string &target, const std::string &content)
        {
            std::ofstream out(target); // out: 文件输出流
            if (!out.is_open())
            {
                return false;
            }
            out.write(content.c_str(), content.size());
            out.close();
            return true;
        }

        // 读文件  conten: 出参, keep: true保留换行符(getline读取默认不保留换行符)
        static bool ReadFile(const std::string &target, std::string *content, bool keep = false)
        {
            (*content).clear();
            std::ifstream in(target);
            if (!in.is_open())
            {
                return false;
            }
            std::string line;              // 出参
            while (std::getline(in, line)) // gteline: 一行一行读
            {
                (*content) += line;
                (*content) += (keep ? "\n" : "");
            }
            in.close();
            return true;
        }
    };

    class StringUtil
    {
    public:
        // 分隔字符串  target: 出参
        static void SplitString(const std::string &src, std::vector<std::string> *target, const std::string &sep)
        {
            // token_compress_on: 合并连续分隔符
            boost::split(*target, src, boost::is_any_of(sep), boost::algorithm::token_compress_on);
        }
    };
}