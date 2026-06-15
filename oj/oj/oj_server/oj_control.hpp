#pragma once

// ============================================================================
// 控制器 Control + 负载均衡 LoadBalance
// 职责: MVC 核心, 协调 Model(题库) + View(页面) + compile_server(判题)
// 调用方: oj_server.cc 的 HTTP 路由处理
// ============================================================================

#include <iostream>
#include <mutex>
#include <vector>
#include <fstream>
#include <jsoncpp/json/json.h>
#include <algorithm>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "../comm/httplib.h"
#include "oj_model.hpp"
#include "oj_view.hpp"

namespace ns_control
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace httplib;
    using namespace ns_model;
    using namespace ns_view;

    // 单台 compile_server 节点
    class Machine
    {
    public:
        std::string ip;        // IP 地址
        int port;              // 端口号
        uint64_t load;         // 当前负载(正在处理的请求数)
        std::mutex *mtx;       // 保护 load 的互斥锁

    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr) {}
        ~Machine() {}

        void IncLoad()  { if (mtx) mtx->lock();   ++load; if (mtx) mtx->unlock(); }
        void DecLoad()  { if (mtx) mtx->lock();   --load; if (mtx) mtx->unlock(); }
        void ResetLoad(){ if (mtx) mtx->lock(); load = 0; if (mtx) mtx->unlock(); }

        uint64_t Load()
        {
            uint64_t _load = 0;
            if (mtx) mtx->lock();
            _load = load;
            if (mtx) mtx->unlock();
            return _load;
        }
    };

    const std::string service_machine = "./conf/service_machine.conf";

    // 负载均衡器: 管理 compile_server 集群的上下线与选择
    class LoadBalance
    {
    private:
        std::vector<Machine> machines;
        std::vector<int> online;   // 在线机器下标
        std::vector<int> offline;  // 离线机器下标
        std::mutex mtx;

    public:
        LoadBalance()
        {
            assert(LoadConf(service_machine));
            LOG(LogLevel::INFO) << "加载 " << service_machine << " 成功";
        }

        // 从配置文件加载 compile_server 列表, 格式: ip:port
        bool LoadConf(const std::string &machine_conf)
        {
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载配置失败";
                return false;
            }

            std::string line;
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens;
                StringUtil::SplitString(line, &tokens, ":");
                if (tokens.size() != 2)
                    continue;

                Machine m;
                m.ip = tokens[0];
                m.port = atoi(tokens[1].c_str());
                m.load = 0;
                m.mtx = new std::mutex();

                online.push_back(machines.size());
                machines.push_back(m);
            }

            in.close();
            return true;
        }

        // 选择负载最低的在线机器
        bool SmartChoice(int *id, Machine **m)
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (online.empty())
            {
                LOG(LogLevel::FATAL) << "所有编译主机离线";
                return false;
            }

            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = (*m)->Load();

            for (size_t i = 1; i < online.size(); i++)
            {
                int curr_id = online[i];
                uint64_t curr_load = machines[curr_id].Load();
                if (curr_load < min_load)
                {
                    min_load = curr_load;
                    *id = curr_id;
                    *m = &machines[curr_id];
                }
            }
            return true;
        }

        // 请求失败时标记机器离线
        void OfflineMachine(int which)
        {
            std::lock_guard<std::mutex> lock(mtx);
            for (auto it = online.begin(); it != online.end(); it++)
            {
                if (*it == which)
                {
                    machines[which].ResetLoad();
                    online.erase(it);
                    offline.push_back(which);
                    break;
                }
            }
        }

        // 恢复所有离线机器(Ctrl+\ 信号触发)
        void OnlineMachine()
        {
            std::lock_guard<std::mutex> lock(mtx);
            online.insert(online.end(), offline.begin(), offline.end());
            offline.clear();
            LOG(LogLevel::INFO) << "所有主机已重新上线";
        }

        void ShowMachines()
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "在线主机: ";
            for (auto id : online) std::cout << id << " ";
            std::cout << "\n离线主机: ";
            for (auto &id : offline) std::cout << id << " ";
            std::cout << std::endl;
        }
    };

    // MVC 控制器
    class Control
    {
    private:
        Model _model;
        View _view;
        LoadBalance _load_balance;

        // 构造判题失败的 JSON 响应
        static void FillJudgeError(std::string *out_json, int status,
                                   const std::string &verdict, const std::string &reason)
        {
            Json::Value value;
            value["status"] = status;
            value["verdict"] = verdict;
            value["reason"] = reason;
            Json::StyledWriter writer;
            *out_json = writer.write(value);
        }

    public:
        Control() = default;
        ~Control() = default;

        // 恢复 compile_server 集群(SigQuit 回调)
        void RecoveryMachine() { _load_balance.OnlineMachine(); }

        // 渲染题目列表页
        bool AllQuestions(std::string *html)
        {
            std::vector<struct Question> all;
            if (!_model.GetAllQuestions(&all))
            {
                *html = "获取题目列表失败";
                return false;
            }
            sort(all.begin(), all.end(), [](const struct Question &a, const struct Question &b) {
                return atoi(a.number.c_str()) < atoi(b.number.c_str());
            });
            _view.AllExpandHtml(all, html);
            return true;
        }

        // 渲染单题详情页
        bool Question(const std::string &number, std::string *html)
        {
            struct Question q;
            if (!_model.GetOneQuestion(number, &q))
            {
                *html = "题目 " + number + " 不存在";
                return false;
            }
            _view.OneExpandHtml(q, html);
            return true;
        }

        // 判题: 拼接测试代码 -> 负载均衡选择 compile_server -> 转发请求
        void Judge(const std::string &number, const std::string &in_json, std::string *out_json)
        {
            // ---- 步骤1: 校验题目 ----
            struct Question q;
            if (!_model.GetOneQuestion(number, &q))
            {
                FillJudgeError(out_json, -404, "SE", "题目 " + number + " 不存在");
                return;
            }

            // ---- 步骤2: 解析用户提交 ----
            Json::Value in_value;
            Json::Reader reader;
            if (!reader.parse(in_json, in_value))
            {
                FillJudgeError(out_json, -400, "SE", "提交数据 JSON 格式错误");
                return;
            }

            std::string code = in_value["code"].asString();
            if (code.empty())
            {
                FillJudgeError(out_json, -1, "SE", "提交的代码为空");
                return;
            }

            // ---- 步骤3: 拼接 用户代码 + tail.cpp 测试用例 ----
            Json::Value compile_value;
            compile_value["input"] = in_value["input"].asString();
            compile_value["code"] = code + "\n" + q.tail;
            compile_value["cpu_limit"] = q.cpu_limit;
            compile_value["mem_limit"] = q.mem_limit;

            Json::FastWriter writer;
            std::string req_json = writer.write(compile_value);

            // ---- 步骤4: 负载均衡转发, 失败则换机器重试 ----
            bool judged = false;
            while (true)
            {
                int id = 0;
                Machine *m = nullptr;
                if (!_load_balance.SmartChoice(&id, &m))
                    break;

                Client cli(m->ip, m->port);
                cli.set_connection_timeout(5, 0);
                cli.set_read_timeout(30, 0);
                m->IncLoad();

                LOG(LogLevel::INFO) << "选择主机 id:" << id << " " << m->ip << ":" << m->port
                                    << " 负载:" << m->Load();

                if (auto res = cli.Post("/compile_and_run", req_json, "application/json;charset=utf-8"))
                {
                    m->DecLoad();
                    if (res->status == 200)
                    {
                        *out_json = res->body;
                        judged = true;
                        LOG(LogLevel::INFO) << "判题请求成功";
                        break;
                    }
                    LOG(LogLevel::ERROR) << "编译服务返回非200, status:" << res->status;
                }
                else
                {
                    m->DecLoad();
                    LOG(LogLevel::ERROR) << "主机 id:" << id << " 离线, 尝试下一台";
                    _load_balance.OfflineMachine(id);
                    _load_balance.ShowMachines();
                }
            }

            // ---- 步骤5: 所有编译机不可用 ----
            if (!judged)
                FillJudgeError(out_json, -503, "SE", "所有编译服务器不可用, 请稍后重试");
        }
    };
}
