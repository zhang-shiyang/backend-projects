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

    // 编译服务器节点
    class Machine
    {
    public:
        std::string ip;
        int port;
        uint64_t load; // 负载
        std::mutex *mtx;

    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr) {}
        ~Machine() {}

        // 提升负载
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

        // 获取负载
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

    // 负载均衡管理器
    class LoadBalance
    {
    private:
        std::vector<Machine> machines;
        std::vector<int> online;
        std::vector<int> offline;
        std::mutex mtx;

    public:
        LoadBalance()
        {
            assert(LoadConf(service_machine));
            LOG(LogLevel::INFO) << "加载 " << service_machine << " 成功";
        }

        // 加载服务器列表
        bool LoadConf(const std::string &machine_conf)
        {
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << "加载配置失败";
                return false;
            }

            std::string line; // 出参
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens; // 出参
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

        // 选择负载最低的机器   轮询+hash
        bool SmartChoice(int *id, Machine **m)
        {
            std::lock_guard<std::mutex> lock(mtx);
            int online_num = online.size();
            if (online_num == 0)
            {
                LOG(LogLevel::FATAL) << " 所有的后端编译主机已经离线, 请事尽快查看";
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

        // 下线机器
        void OfflineMachine(int which)
        {
            std::lock_guard<std::mutex> lock(mtx);
            for (auto it = online.begin(); it != online.end(); it++)
            {
                // 找到要下线的机器id
                if (*it == which)
                {
                    machines[which].ResetLoad(); 
                    online.erase(it);          
                    offline.push_back(which);   
                    break;
                }
            }
        }

        // 全部上线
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

    // MVC 核心控制器
    class Control
    {
    private:
        Model _model;              
        View _view;                
        LoadBalance _load_balance; 

    public:
        Control() = default;
        ~Control() = default;

    public:
        void RecoveryMachine()
        {
            _load_balance.OnlineMachine();
        }

        // 获取题目列表网页
        bool AllQuestions(std::string *html)
        {              
            std::vector<struct Question> all; // 出参
            if (_model.GetAllQuestions(&all))
            {
                sort(all.begin(), all.end(), [](const struct Question &q1, const struct Question &q2)
                     {
                         return atoi(q1.number.c_str()) < atoi(q2.number.c_str()); // 升序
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
            struct Question q; // 出参
            if (_model.GetOneQuestion(number, &q))
            {
                _view.OneExpandHtml(q, html);
                return true;
            }
            *html = "题目 " + number + " 不存在";
            return false;
        }

        // 判题逻辑
        void Judge(const std::string &number, const std::string& in_json, std::string *out_json)
        {
            struct Question q; 
            if (!_model.GetOneQuestion(number, &q))
                return;
                                      
            Json::Value in_value;  // 出参
            Json::Reader reader;                         
            reader.parse(in_json, in_value);                
            std::string code = in_value["code"].asString(); 

            Json::Value compile_value;    // 出参                           
            compile_value["input"] = in_value["input"].asString();    
            compile_value["code"] = code + "\n" + q.tail;             
            compile_value["cpu_limit"] = q.cpu_limit;                 
            compile_value["mem_limit"] = q.mem_limit;   

            Json::FastWriter writer;                                  
            std::string req_json = writer.write(compile_value); 

            while (true)
            {
                int id = 0;     // 出参
                Machine *m = nullptr;  // 出参
                if (!_load_balance.SmartChoice(&id, &m))
                    break;

                Client cli(m->ip, m->port);
                m->IncLoad(); 

                LOG(LogLevel::INFO) << " 选择主机成功, 主机id: " << id << " 详情: " << m->ip << ":"
                                    << m->port << " 当前主机的负载是: " << m->Load();

                
                if (auto res = cli.Post("/compile_and_run", req_json, "application/json;charset=utf-8"))
                {
                    if (res->status == 200)
                    {
                        *out_json = res->body; 
                        m->DecLoad();          
                        LOG(LogLevel::INFO) << "请求编译和运行服务成功...";
                        break;
                    }
                    m->DecLoad();
                }
                else
                {
                    LOG(LogLevel::ERROR) << " 当前请求的主机id: " << id << " 详情: " << m->ip << ":" << m->port
                                         << " 可能已经离线";
                    _load_balance.OfflineMachine(id);
                    _load_balance.ShowMachines();
                }
            }
        }
    };
}
