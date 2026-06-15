#pragma once

// ============================================================================
// 公共工具 Util
// 职责: 临时文件路径拼接、文件读写、字符串分割、沙箱常量
// 使用方: compile_server 和 oj_server 均依赖
// ============================================================================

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

// --- 沙箱相关常量 ---
const std::string temp_path = "./temp/";       // 编译运行临时文件目录
const int kCompileTimeoutSec = 10;             // 编译最大等待(秒)
const int kMaxOutputBytes = 64 * 1024;         // 单文件最大输出 64KB
const int kWallClockExtraSec = 3;              // 墙钟超时 = cpu_limit + 此值

namespace UtilModule
{
    class TimeUtil
    {
    public:
        static std::string GetTimeStamp()
        {
            struct timeval _time;
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec);
        }

        // 毫秒时间戳, 用于生成唯一临时文件名
        static std::string GetTimeMs()
        {
            struct timeval _time;
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec * 1000 + _time.tv_usec / 1000);
        }
    };

    // 临时文件路径: temp/{file_name}.{suffix}
    class PathUtil
    {
    public:
        static std::string AddSuffix(const std::string &file_name, const std::string &suffix)
        {
            return temp_path + file_name + suffix;
        }

        static std::string Src(const std::string &file_name)          { return AddSuffix(file_name, ".cpp"); }
        static std::string Exe(const std::string &file_name)          { return AddSuffix(file_name, ".exe"); }
        static std::string CompileError(const std::string &file_name) { return AddSuffix(file_name, ".compile_error"); }
        static std::string Stdin(const std::string &file_name)        { return AddSuffix(file_name, ".stdin"); }
        static std::string Stdout(const std::string &file_name)       { return AddSuffix(file_name, ".stdout"); }
        static std::string Stderr(const std::string &file_name)       { return AddSuffix(file_name, ".stderr"); }
    };

    class FileUtil
    {
    public:
        static bool IsFileExists(const std::string &path_name)
        {
            struct stat st;
            return stat(path_name.c_str(), &st) == 0;
        }

        // 时间戳 + 原子自增 ID, 保证并发下文件名唯一
        static std::string UniqFileName()
        {
            static std::atomic_uint id(0);
            id++;
            return TimeUtil::GetTimeMs() + "_" + std::to_string(id);
        }

        static bool WriteFile(const std::string &target, const std::string &content)
        {
            std::ofstream out(target);
            if (!out.is_open()) return false;
            out.write(content.c_str(), content.size());
            out.close();
            return true;
        }

        // keep=true 保留换行符(读取代码/描述时需要)
        static bool ReadFile(const std::string &target, std::string *content, bool keep = false)
        {
            (*content).clear();
            std::ifstream in(target);
            if (!in.is_open()) return false;

            std::string line;
            while (std::getline(in, line))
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
        static void SplitString(const std::string &src, std::vector<std::string> *target,
                                const std::string &sep)
        {
            boost::split(*target, src, boost::is_any_of(sep), boost::algorithm::token_compress_on);
        }
    };
}
