#pragma once

#include <signal.h>
#include <jsoncpp/json/json.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "compiler.hpp"
#include "runner.hpp"

namespace compile_and_runModule
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace compilerModule;
    using namespace runnerModule;

    class CompileAndRun
    {
    public:
        // 清理临时文件
        static void RemoveTempFile(const std::string &file_name)
        {
            std::string _src = PathUtil::Src(file_name);
            if (FileUtil::IsFileExists(_src))
                unlink(_src.c_str());

            std::string _execute = PathUtil::Exe(file_name);
            if (FileUtil::IsFileExists(_execute))
                unlink(_execute.c_str());

            std::string _compiler_error = PathUtil::CompileError(file_name);
            if (FileUtil::IsFileExists(_compiler_error))
                unlink(_compiler_error.c_str());

            std::string _stdin = PathUtil::Stdin(file_name);
            if (FileUtil::IsFileExists(_stdin))
                unlink(_stdin.c_str());

            std::string _stdout = PathUtil::Stdout(file_name);
            if (FileUtil::IsFileExists(_stdout))
                unlink(_stdout.c_str());

            std::string _stderr = PathUtil::Stderr(file_name);
            if (FileUtil::IsFileExists(_stderr))
                unlink(_stderr.c_str());
        }

        // 状态码转中文描述
        static std::string CodeToDesc(int code, const std::string &file_name)
        {
            std::string desc; // 出参
            switch (code)
            {
            case 0:
                desc = "编译运行成功";
                break;
            case -1:
                desc = "提交的代码是空";
                break;
            case -2:
                desc = "未知错误";
                break;
            case -3:
                // desc = "代码编译的时候发送了错误";
                //  读取编译错误文件的内容, 追加到desc字符串
                FileUtil::ReadFile(PathUtil::CompileError(file_name), &desc, true);
                break;
            case SIGABRT: // 6
                desc = "内存超过范围";
                break;
            case SIGXCPU: // 24
                desc = "CPU使用超时";
                break;
            case SIGFPE: // 8
                desc = "浮点数溢出";
                break;
            default:
                desc = "未知: " + std::to_string(code);
                break;
            }

            return desc;
        }

        /****************************
         * 输入: 用户提交的代码 + 配置（JSON 字符串）
         * code: 用户提交的代码
         * input: 用户给自己提交的代码对应的输入，不做处理
         * cpu_limit: 时间要求
         * mem_limit: 空间要求
         *
         * 输出: 判题结果（运行状态、输出、错误信息）→ 也是 JSON 字符串
         * 必填:
         * status: 状态码
         * reason: 请求结果
         * 选填:
         * stdout: 我的程序运行完的结果
         * stderr: 我的程序运行完的错误结果
         *
         * 参数:
         * in_json: {"code":"#include...", "input":"", "cpu_limit":1, "mem_limit":10240}
         * out_json: {"status":"0", "reason":"", "stdout":"", "stderr":""}
         *
         *
         *****************************/
        // 总入口函数
        static void Start(const std::string &in_json, std::string *out_json)
        {
            Json::Value in_value;            // 出参
            Json::Reader reader;             // Json解析器
            reader.parse(in_json, in_value); // 把in_json解析成in_value对象

            // 从in_value对象中提取参数
            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            int status_code = 0;   // 状态码
            Json::Value out_value; // 出参
            int run_result = 0;    // 返回结果
            std::string file_name; // 内部生成的唯一文件名(用来区分不同用户请求)

            // 1. 检查用户代码是否为空
            if (code.size() == 0)
            {
                status_code = -1; // 代码为空
                goto END;
            }

            // 2. 生成唯一文件名
            file_name = FileUtil::UniqFileName();

            // 3. 把用户代码写入.cpp源文件
            if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
            {
                status_code = -2; // 写文件失败
                goto END;
            }

            // 4. 编译代码
            if (!Compiler::Compile(file_name))
            {
                status_code = -3; // 编译失败
                goto END;
            }

            // 5. 运行程序
            run_result = Runner::Run(file_name, cpu_limit, mem_limit);
            if (run_result < 0)
            {
                status_code = -2; // 未知错误
            }
            else if (run_result > 0)
            {
                status_code = run_result; // 程序运行崩溃了
            }
            else
            {
                status_code = 0; // 运行成功
            }
        // ----------------结果输出-----------------------
        END:    
            out_value["status"] = status_code; // 状态码
            out_value["reason"] = CodeToDesc(status_code, file_name); // 状态描述

            // 6. 如果完全成功, 读取程序输出和错误, 返回给用户
            if(status_code == 0)
            {
                std::string _stdout; // 出参
                FileUtil::ReadFile(PathUtil::Stdout(file_name), &_stdout, true);
                out_value["stdout"] = _stdout; // 程序正常输出

                std::string _stderr;
                FileUtil::ReadFile(PathUtil::Stderr(file_name), &_stderr, true);
                out_value["stderr"] = _stderr; // 程序错误输出
            }

            // 7. 把结果转为JSON字符串, 返回给调用者
            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            // 8. 清理所有临时文件(.cpp .exe .in .out .err... )
            RemoveTempFile(file_name);
        }
    };
}