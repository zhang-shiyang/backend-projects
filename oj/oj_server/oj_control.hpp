#pragma once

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

    // 编译服务器节点信息
    class Machine
    {
    public:
        std::string ip;   // IP
        int port;         // 端口
        uint64_t load;    // 负载
        std::mutex *mtx;  // 互斥锁(线程安全)

    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr) {}
        ~Machine() {}

        // 增加负载
        void IncLoad()
        {
            if (mtx) mtx->lock();
            ++load;
            if (mtx) mtx->unlock();
        }

        // 减少负载
        void DecLoad()
        {
            if (mtx) mtx->lock();
            --load;
            if (mtx) mtx->unlock();
        }

        // 重置负载
        void ResetLoad()
        {
            if (mtx) mtx->lock();
            load = 0;
            if (mtx) mtx->unlock();
        }

        // 获取当前负载
        uint64_t Load()
        {
            uint64_t _load = 0;
            if (mtx) mtx->lock();
            _load = load;
            if (mtx) mtx->unlock();
            return _load;
        }
    };

    const std::string service_machine = "./conf/service_machine.conf"; // 编译服务器配置

    // 负载均衡管理器：选择最优编译服务器
    class LoadBalance
    {
    private:
        std::vector<Machine> machines; // 所有服务器
        std::vector<int> online;       // 在线ID列表
        std::vector<int> offline;      // 离线ID列表
        std::mutex mtx;                // 锁

    public:
        LoadBalance()
        {
            assert(LoadConf(service_machine));
            LOG(LogLevel::INFO) << "加载 " << service_machine << " 成功";
        }

        // 加载服务器配置
        bool LoadConf(const std::string &machine_conf)
        {
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载配置失败";
                return false;
            }

            std::string line;
            while (std::getline(in, line)) // 按行读取
            {
                std::vector<std::string> tokens; // 存放分割数据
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

        // 智能选择：负载最低的机器
        bool SmartChoice(int *id, Machine **m)
        {
            std::lock_guard<std::mutex> lock(mtx);
            int online_num = online.size();
            if (online_num == 0)
            {
                LOG(LogLevel::FATAL) << "所有编译主机离线";
                return false;
            }

            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = (*m)->Load();

            for (int i = 1; i < online_num; i++)
            {
                int curr_id = online[i];
                uint64_t curr_load = machines[curr_id].Load();
                if (curr_load<min_load)
                {
                    min_load = curr_load;
                    *id = curr_id;
                    *m = &machines[curr_id];
                }
            }
            return true;
        }

        // 下线指定机器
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

        // 全部机器重新上线
        void OnlineMachine()
        {
            std::lock_guard<std::mutex> lock(mtx);
            online.insert(online.end(), offline.begin(), offline.end());
            offline.clear();
            LOG(LogLevel::INFO) << "所有主机已重新上线";
        }

        // 展示机器状态
        void ShowMachines()
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "在线主机: ";
            for (auto id : online)
            {
                std::cout << id << " ";
            }
            std::cout << "\n离线主机: ";
            for (auto &id : offline)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;
        }
    };

    // 控制器：MVC核心，调度Model + View + 负载均衡
    class Control
    {
    private:
        Model _model;               // 数据层
        View _view;                 // 视图层
        LoadBalance _load_balance;  // 负载均衡

    public:
        Control() = default;
        ~Control() = default;

    public:
        // 恢复所有机器上线
        void RecoveryMachine()
        {
            _load_balance.OnlineMachine();  
        }

        // 获取题目列表页面
        bool AllQuestions(std::string *html)
        {              
            std::vector<struct Question> all;
            if (_model.GetAllQuestions(&all))
            {
                // 按题号升序排序
                sort(all.begin(), all.end(), [](const struct Question &q1, const struct Question &q2)
                     {
                         return atoi(q1.number.c_str()) < atoi(q2.number.c_str());
                     });
                _view.AllExpandHtml(all, html);
                return true;
            }
            *html = "获取题目列表失败";
            return false;
        }

        // 获取单题页面
        bool Question(const std::string &number, std::string *html)
        {
            struct Question q;
            if (_model.GetOneQuestion(number, &q))
            {
                _view.OneExpandHtml(q, html);
                return true;
            }
            *html = "题目 " + number + " 不存在";
            return false;
        }

        // 代码判题：转发到编译服务器执行
        void Judge(const std::string &number, const std::string& in_json, std::string *out_json)
        {
            struct Question q; 
            if (!_model.GetOneQuestion(number, &q))
                return;
            
            // 解析用户提交代码
            Json::Value in_value;
            Json::Reader reader;                         
            reader.parse(in_json, in_value);                
            std::string code = in_value["code"].asString(); 

            // 拼接用户代码 + 测试用例
            Json::Value compile_value;                         
            compile_value["input"] = in_value["input"].asString();    
            compile_value["code"] = code + "\n" + q.tail;             
            compile_value["cpu_limit"] = q.cpu_limit;                 
            compile_value["mem_limit"] = q.mem_limit;   

            Json::FastWriter writer;                                  
            std::string req_json = writer.write(compile_value); 

            // 选择机器并转发请求
            while (true)
            {
                int id = 0;
                Machine *m = nullptr;
                if (!_load_balance.SmartChoice(&id, &m))
                    break;

                Client cli(m->ip, m->port);
                m->IncLoad(); 

                LOG(LogLevel::INFO) << " 选择主机成功, 主机id: " << id << " " << m->ip << ":"
                                    << m->port << " 当前主机的负载是: " << m->Load();

                // 请求编译运行服务
                if (auto res = cli.Post("/compile_and_run", req_json, "application/json;charset=utf-8"))
                {
                    if (res->status == 200)
                    {
                        *out_json = res->body; 
                        m->DecLoad();          
                        LOG(LogLevel::INFO) << "请求编译运行服务成功";
                        break;
                    }
                    m->DecLoad();
                }
                else
                {
                    // 请求失败：机器下线
                    LOG(LogLevel::ERROR) << " 当前请求的主机id: " << id << " 详情: " << m->ip << ":" << m->port
                                         << " 可能已经离线";
                    _load_balance.OfflineMachine(id);
                    _load_balance.ShowMachines();
                }
            }
        }
    };
}
