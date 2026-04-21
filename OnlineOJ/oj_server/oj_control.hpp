#pragma once

#include <iostream>
#include <mutex>
#include <vector>
#include <fstream>
#include <jsoncpp/json/json.h>
#include "../comm/Log.hpp"
#include "../comm/Util.hpp"
#include "../comm/httplib.h"
//#include "oj_model.hpp"
#include "oj_model2.hpp"
#include "oj_view.hpp"

namespace ControlModule
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ns_model;
    using namespace ns_view;
    using namespace httplib;

    // 提供服务的主机
    class Machine
    {
    public:
        std::string ip;  // 编译服务的ip
        int port;        // 编译服务的port
        uint64_t load;   // 编译服务的负载
        std::mutex *mtx; // 互斥锁指针(锁不可拷贝,用指针存储)
    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr)
        {
        }
        ~Machine()
        {
        }

    public:
        // 提升主机负载   锁守卫？？？
        void IncLoad()
        {
            if (mtx)
                mtx->lock();
            ++load;
            if (mtx)
                mtx->unlock();
        }

        // 减少主机负载
        void DecLoad()
        {
            if (mtx)
                mtx->lock();
            --load;
            if (mtx)
                mtx->unlock();
        }

        // 重置主机负载
        void ResetLoad()
        {
            if (mtx)
                mtx->lock();
            load = 0;
            if (mtx)
                mtx->unlock();
        }

        // 获取主机负载
        uint64_t Load()
        {
            uint64_t _load = 0;
            if (mtx)
                mtx->lock();
            _load = load;
            if (mtx)
                mtx->unlock();

            return _load;
        }
    };

    // 配置文件路径: 后端服务器机器列表
    const std::string service_machine = "./conf/service_machine.conf";
    // 负载均衡模块
    class LoadBalance
    {
    private:
        // 每一台主机都有自己的下标, 充当当前主机的id
        std::vector<Machine> machines;
        // 所有在线的主机id
        std::vector<int> online;
        // 所有离线的主机id
        std::vector<int> offline;
        // 保证LoadBalance的数据安全
        std::mutex mtx;

    public:
        // 构造: 自动加载配置文件
        LoadBalance()
        {
            assert(LoadConf(service_machine));
            LOG(LogLevel::INFO) << "加载 " << service_machine << " 成功";
        }

    public:
        // 加载机器配置文件（ip:port）, 初始化机器列表+在线机器列表
        bool LoadConf(const std::string &machine_conf)
        {
            // 打开配置文件
            std::ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(LogLevel::FATAL) << " 加载: " << machine_conf << " 失败";
                return false;
            }

            // 按行读取配置
            std::string line; // 出参
            while (std::getline(in, line))
            {
                std::vector<std::string> tokens; // 出参
                // 按冒号切分ip和port
                StringUtil::SplitString(line, &tokens, ":");

                // 格式非法跳过
                if (tokens.size() != 2)
                {
                    LOG(LogLevel::WARNING) << " 切分 " << line << " 失败";
                    continue;
                }

                // 构建机器对象
                Machine m;
                m.ip = tokens[0];
                m.port = atoi(tokens[1].c_str());
                m.load = 0;
                m.mtx = new std::mutex(); // 初始化互斥锁

                // 先存下标, 再存对象, 保证online和machines一一对应
                online.push_back(machines.size());
                machines.push_back(m);
            }

            in.close();
            return true;
        }

        // 智能选择：负载最低的主机   id:出参,选中机器的下标。 m:出参,选中机器的对象指针
        bool SmartChoice(int *id, Machine **m)
        {
            mtx.lock(); // 加锁保证线程安全

            // 负载均衡的算法
            // 1. 随机数+hash
            // 2. 轮询+hash 选择

            // 判断当前在线机器数
            int online_num = online.size();
            if (online_num == 0)
            {
                mtx.unlock();
                LOG(LogLevel::FATAL) << " 所有的后端编译主机已经离线, 请运维的同事尽快查看";
                return false;
            }

            // 初始化: 默认选第一台在线机器
            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = machines[online[0]].Load();

            // 遍历所有在线机器, 找到负载最小的
            for (int i = 1; i < online_num; i++)
            {
                int curr_id = online[i];
                uint64_t curr_load = machines[curr_id].Load();

                // 更新最小负载&选中机器
                if (min_load > curr_load)
                {
                    min_load = curr_load;
                    *id = curr_id;
                    *m = &machines[curr_id];
                }
            }

            mtx.unlock(); // 解锁
            return true;
        }

        // 将指定id的主机下线(从在线列表中移除,加入离线列表)
        void OfflineMachine(int which)
        {
            mtx.lock(); // 加锁

            // 遍历在线机器列表
            for (auto iter = online.begin(); iter != online.end(); iter++)
            {
                // 找到要下线的机器id
                if (*iter == which)
                {
                    machines[which].ResetLoad(); // 重置该主机负载为0
                    online.erase(iter);          // 从在线列表移除
                    offline.push_back(which);    // 加入离线列表
                    break;
                }
            }

            mtx.unlock(); // 解锁
        }

        // 批量重新上线所有离线机器
        void OnlineMachine()
        {
            mtx.lock(); // 加锁

            // 把offline列表里的所有机器, 全部移回online列表
            online.insert(online.end(), offline.begin(), offline.end());
            // 清空offline
            offline.erase(offline.begin(), offline.end());

            mtx.unlock(); // 解锁

            LOG(LogLevel::INFO) << "所有的主机又上线啦！";
        }

        // 调试专用: 打印在线/离线主机列表
        void ShowMachines()
        {
            mtx.lock(); // 加锁

            // 打印在线主机ID
            std::cout << "当前在线主机列表: ";
            for (auto &id : online)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;

            // 打印离线主机ID
            std::cout << "当前离线主机列表: ";
            for (auto &id : offline)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;

            mtx.unlock(); // 解锁
        }
    };

    // 核心业务逻辑控制器(整个项目的总大脑)
    class Control
    {
    private:
        Model _model;              // 数据层: 提供编译、存储、数据库等后台数据能力
        View _view;                // 视图层: 渲染网页、HTML页面展示
        LoadBalance _load_balance; // 负载均衡器: 核心调度、迭代器、管理主机

    public:
        Control() {};
        ~Control() {};

    public:
        // 恢复所有机器: 一键把离线机器全部上线
        void RecoveryMachine()
        {
            // 调用负载均衡器
            _load_balance.OnlineMachine();
        }

        // 根据题库,拼接成一个完整的题目列表网页
        // html: 出参, 最终生成的网页
        bool AllQuestions(std::string *html)
        {
            bool ret = true;                  // 标记成功/失败
            std::vector<struct Question> all; // 出参: 存放所有题目

            // 1. 调用Model层,从文件/数据库中拿所有题目
            if (_model.GetAllQuestions(&all))
            {
                // 2. 排序: 安装题目编号从小到大排序(题号转成数字)
                sort(all.begin(), all.end(), [](const struct Question &q1, const struct Question &q2)
                     {
                         return atoi(q1.number.c_str()) < atoi(q2.number.c_str()); // 升序
                     });

                // 3. 调用View层,把题目列表渲染成网页
                _view.AllExpandHtml(all, html);
            }
            else
            {
                // 获取题目失败, 返回错误页面
                *html = "获取题目失败,形成题目列表失败";
                ret = false;
            }

            return ret;
        }

        // 根据用户指定的题目编号,获取这道题的详情,并渲染成网页
        // html: 出参，最终生成的题目详情网页
        bool Question(const std::string &number, std::string *html)
        {
            bool ret = true;
            struct Question q; // 出参: 存放单道题目的所有信息

            // 1. 调用Model,根据题目编号去获取这道题的数据
            if (_model.GetOneQuestion(number, &q))
            {
                // 2. 拿到题目,交给View渲染成网页
                _view.OneExpandHtml(q, html);
            }
            else
            {
                // 3. 没找到这道题,返回错误提示
                *html = "指定题目: " + number + " 不存在!";
                ret = false;
            }

            return ret;
        }

        // code: #include...
        // input: ""
        // 根据题目编号和用户提交信息,判题并返回结果   out_json: 出参
        void Judge(const std::string &number, const std::string in_json, std::string *out_json)
        {
            // 根据题目编号,获取对应题目详情
            struct Question q; // 出参
            if (!_model.GetOneQuestion(number, &q))
            {
                return;
            }

            // 反序列化用户输入JSON,拿到用户提交的源代码
            Json::Reader reader;                            // 创建JSON解析器对象
            Json::Value in_value;                           // 出参
            reader.parse(in_json, in_value);                // 解析JSON字符串, 存入in_value
            std::string code = in_value["code"].asString(); // 提取code字段,并转为string类型

            // 拼接用户代码+题目测试代码, 构造编译运行请求JSON
            Json::Value compile_value;                                // 出参
            compile_value["input"] = in_value["input"].asString();    // 测试输入
            compile_value["code"] = code + "\n" + q.tail;             // 完整可运行代码
            compile_value["cpu_limit"] = q.cpu_limit;                 // CPU限制
            compile_value["mem_limit"] = q.mem_limit;                 // 内存限制
            Json::FastWriter writer;                                  // 创建JSON快速序列化对象
            std::string compile_string = writer.write(compile_value); // 将JSON数据对象序列化为JSON字符串

            // 负载均衡: 循环选择可用主机
            while (true)
            {
                int id = 0;           // 出参
                Machine *m = nullptr; // 出参
                // 智能选择负载最低的主机,无可用主机则退出
                if (!_load_balance.SmartChoice(&id, &m))
                {
                    break;
                }

                // 向选中主机发送编译运行请求
                Client cli(m->ip, m->port);
                m->IncLoad(); // 主机负载+1
                LOG(LogLevel::INFO) << " 选择主机成功, 主机id: " << id << " 详情: " << m->ip << ":"
                                    << m->port << " 当前主机的负载是: " << m->Load();

                // POST请求执行编译运行
                if (auto res = cli.Post("/compile_and_run", compile_string, "application/json;charset=utf-8"))
                {
                    // 请求成功, 返回结果
                    if (res->status == 200)
                    {
                        *out_json = res->body; // 输出结果
                        m->DecLoad();          // 主机负载-1
                        LOG(LogLevel::INFO) << "请求编译和运行服务成功...";
                        break;
                    }
                    // 请求失败,负载-1
                    m->DecLoad();
                }
                else
                {
                    // 主机不可用, 标记下线
                    LOG(LogLevel::ERROR) << " 当前请求的主机id: " << id << " 详情: " << m->ip << ":" << m->port
                                         << " 可能已经离线";
                    _load_balance.OfflineMachine(id);
                    _load_balance.ShowMachines();
                }
            }
        }
    };
}

