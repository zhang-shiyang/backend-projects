#pragma once

#include <signal.h>
#include <jsoncpp/json/json.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "compiler.hpp"
#include "runner.hpp"

namespace ns_compile_and_run
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ns_compiler;
    using namespace ns_runner;

    // 编译运行模块: 整合编译、运行、结果返回、临时文件清理
    class CompileAndRun
    {
    public:
        // 清理本次请求产生的所有临时文件
        static void RemoveTempFile(const std::string &file_name)
        {
            unlink(PathUtil::Src(file_name).c_str());
            unlink(PathUtil::Exe(file_name).c_str());
            unlink(PathUtil::CompileError(file_name).c_str());
            unlink(PathUtil::Stdin(file_name).c_str());
            unlink(PathUtil::Stdout(file_name).c_str());
            unlink(PathUtil::Stderr(file_name).c_str());
        }

        // 状态码转描述信息
        static std::string CodeToDesc(int code, const std::string &file_name)
        {
            std::string desc;
            switch (code)
            {
            case 0:
                desc = "编译运行成功";
                break;
            case -1:
                desc = "提交的代码为空";
                break;
            case -2:
                desc = "未知错误";
                break;
            case -3:
                FileUtil::ReadFile(PathUtil::CompileError(file_name), &desc, true);
                break;
            case SIGABRT:
                desc = "内存超过限制";
                break;
            case SIGXCPU:
                desc = "CPU使用超时";
                break;
            case SIGFPE:
                desc = "浮点数溢出";
                break;
            default:
                desc = "未知错误: " + std::to_string(code);
                break;
            }
            return desc;
        }

        // 编译运行服务入口
        // 输入: JSON字符串(代码、输入、资源限制)
        // 输出: JSON字符串(状态、描述、运行结果)
        static void Start(const std::string &in_json, std::string *out_json)
        {
            Json::Value in_value;
            Json::Reader reader;
            reader.parse(in_json, in_value);

            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            int status_code = 0; // 状态码
            int run_result = 0;  // 运行结果
            Json::Value out_value; // 出参
            std::string file_name;

            // 代码为空
            if (code.size() == 0)
            {
                status_code = -1;
                goto END;
            }

            // 生成唯一文件名
            file_name = FileUtil::UniqFileName();

            // 写入源文件
            if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
            {
                status_code = -2;
                goto END;
            }

            // 编译
            if (!Compiler::Compile(file_name))
            {
                status_code = -3;
                goto END;
            }

            // 运行
            run_result = Runner::Run(file_name, cpu_limit, mem_limit);
            if (run_result < 0)
                status_code = -2;
            else if (run_result > 0)
                status_code = run_result;
            else
                status_code = 0; // 运行成功


        END:
            out_value["status"] = status_code;                        
            out_value["reason"] = CodeToDesc(status_code, file_name); 

            // 运行成功, 读取输出
            if (status_code == 0)
            {
                std::string stdout_str; // 出参
                FileUtil::ReadFile(PathUtil::Stdout(file_name), &stdout_str, true);
                out_value["stdout"] = stdout_str; 

                std::string stderr_str;
                FileUtil::ReadFile(PathUtil::Stderr(file_name), &stderr_str, true);
                out_value["stderr"] = stderr_str; 
            }

            // 构造返回JSON
            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            // 清理临时文件
            RemoveTempFile(file_name);
        }
    };
}