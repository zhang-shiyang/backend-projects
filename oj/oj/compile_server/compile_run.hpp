#pragma once

// ============================================================================
// 编译运行模块 CompileAndRun
// 职责: 接收 JSON 请求, 完成 编译->运行->判题->清理 全流程
// 调用方: compile_server.cc 的 POST /compile_and_run 接口
// ============================================================================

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

    class CompileAndRun
    {
    public:
        // 删除本次判题产生的全部临时文件
        static void RemoveTempFile(const std::string &file_name)
        {
            if (file_name.empty())
                return;

            unlink(PathUtil::Src(file_name).c_str());
            unlink(PathUtil::Exe(file_name).c_str());
            unlink(PathUtil::CompileError(file_name).c_str());
            unlink(PathUtil::Stdin(file_name).c_str());
            unlink(PathUtil::Stdout(file_name).c_str());
            unlink(PathUtil::Stderr(file_name).c_str());
        }

        // 将底层 status_code 映射为 OJ 标准 verdict
        // 0=正常, >0=信号, >=128=exit非零, 负数=内部错误
        static std::string StatusToVerdict(int status_code, const std::string &stdout_str)
        {
            switch (status_code)
            {
            case -1:
                return "SE"; // 代码为空
            case -2:
                return "SE"; // 系统错误
            case -3:
                return "CE"; // 编译失败
            case SIGXCPU:
                return "TLE"; // CPU/墙钟超时
            case SIGABRT:
                return "MLE"; // 内存超限
            case SIGFPE:
            case SIGSEGV:
            case SIGBUS:
                return "RE"; // 运行时异常
            case 0:
                // 根据 tail.cpp 测试输出判断 WA
                if (stdout_str.find("Failed") != std::string::npos ||
                    stdout_str.find("没有通过") != std::string::npos)
                    return "WA";
                return "AC";
            default:
                if (status_code >= 128 || status_code > 0)
                    return "RE";
                return "SE";
            }
        }

        // 将 verdict 转为前端展示的中文描述
        static std::string VerdictToReason(const std::string &verdict, int status_code,
                                           const std::string &file_name)
        {
            if (verdict == "AC") return "通过 (Accepted)";
            if (verdict == "WA") return "答案错误 (Wrong Answer)";
            if (verdict == "TLE") return "CPU 超时 (Time Limit Exceeded)";
            if (verdict == "MLE") return "内存超限 (Memory Limit Exceeded)";
            if (verdict == "RE") return "运行时错误 (Runtime Error)";
            if (verdict == "CE")
            {
                std::string desc;
                FileUtil::ReadFile(PathUtil::CompileError(file_name), &desc, true);
                return desc.empty() ? "编译错误 (Compile Error)" : desc;
            }
            if (verdict == "SE" && status_code == -1)
                return "提交的代码为空";
            return "系统错误 (System Error)";
        }

        // 编译运行服务主入口
        // 输入 JSON: { "code", "input", "cpu_limit", "mem_limit" }
        // 输出 JSON: { "status", "verdict", "reason", "stdout?", "stderr?" }
        static void Start(const std::string &in_json, std::string *out_json)
        {
            // ---- 步骤1: 解析请求 JSON ----
            Json::Value in_value;
            Json::Reader reader;
            if (!reader.parse(in_json, in_value))
            {
                Json::Value err;
                err["status"] = -2;
                err["verdict"] = "SE";
                err["reason"] = "请求 JSON 格式错误";
                Json::StyledWriter writer;
                *out_json = writer.write(err);
                return;
            }

            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            int status_code = 0;
            Json::Value out_value;
            std::string file_name;
            std::string stdout_str;
            std::string stderr_str;

            // ---- 步骤2: 校验并执行编译运行 ----
            if (code.empty())
            {
                status_code = -1;
            }
            else
            {
                file_name = FileUtil::UniqFileName();

                if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
                    status_code = -2;
                else if (!FileUtil::WriteFile(PathUtil::Stdin(file_name), input))
                    status_code = -2;
                else if (!Compiler::Compile(file_name))
                    status_code = -3;
                else
                {
                    int run_result = Runner::Run(file_name, cpu_limit, mem_limit);
                    status_code = (run_result < 0) ? -2 : run_result;
                }
            }

            // ---- 步骤3: 读取程序输出 ----
            if (status_code == 0 || status_code >= 128 ||
                (status_code > 0 && status_code != SIGXCPU && status_code != SIGABRT))
            {
                FileUtil::ReadFile(PathUtil::Stdout(file_name), &stdout_str, true);
                FileUtil::ReadFile(PathUtil::Stderr(file_name), &stderr_str, true);
            }

            // ---- 步骤4: 构造响应 JSON ----
            std::string verdict = StatusToVerdict(status_code, stdout_str);
            out_value["status"] = status_code;
            out_value["verdict"] = verdict;
            out_value["reason"] = VerdictToReason(verdict, status_code, file_name);
            if (!stdout_str.empty()) out_value["stdout"] = stdout_str;
            if (!stderr_str.empty()) out_value["stderr"] = stderr_str;

            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            // ---- 步骤5: 清理临时文件 ----
            RemoveTempFile(file_name);
        }
    };
}
