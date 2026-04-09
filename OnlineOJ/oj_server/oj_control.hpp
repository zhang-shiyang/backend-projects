#pragma once

#include <iostream>
#include <mutex>
#include <vector>
#include<fstream>
#include"../comm/Log.hpp"
#include"../comm/Util.hpp"
#include "oj_model.hpp"
#include"oj_view.hpp"

namespace ControlModule
{
    using namespace LogModule;
    using namespace UtilModule;
    using namespace ModelModule;
    using namespace ViewModel;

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
            LOG(LogLevel::INFO) << "加载 " << service_machine << " 成功\n";
        }

    public:
        // 加载机器配置文件（ip:port）, 初始化机器列表+在线机器列表
        bool LoadConf(const std::string &machine_conf)
        {
            // 打开配置文件
            std::ifstream in(machine_conf);
            if(!in.is_open())
            {
                LOG(LogLevel::FATAL) << " 加载: " << machine_conf << " 失败" << "\n";
                return false;
            }

            // 按行读取配置
            std::string line; // 出参
            while(std::getline(in,line))
            {
                std::vector<std::string> tokens; // 出参
                // 按冒号切分ip和port
                StringUtil::SplitString(line, &tokens, ":");

                // 格式非法跳过
                if(tokens.size()!=2)
                {
                    LOG(LogLevel::WARNING) << " 切分 " << line << " 失败" << "\n";
                    continue;
                }

                // 构建机器对象
                Machine m;
                m.ip=tokens[0];
                m.port = atoi(tokens[1].c_str());
                m.load = 0;
                m.mtx = new std::mutex(); //初始化互斥锁

                // 先存下标, 再存对象, 保证online和machines一一对应
                online.push_back(machines.size());
                machines.push_back(m);
            }

            in.close();
            return true;
        }

        // 智能选择：负载最低的主机   id:出参,选中机器的下标。 m:出参,选中机器的对象指针
        bool SmartChoice(int* id,Machine** m)
        {
            mtx.lock(); // 加锁保证线程安全

            // 负载均衡的算法
            // 1. 随机数+hash
            // 2. 轮询+hash 选择

            // 判断当前在线机器数
            int online_num = online.size();
            if(online_num==0)
            {
                mtx.unlock();
                LOG(LogLevel::FATAL) << " 所有的后端编译主机已经离线, 请运维的同事尽快查看" << "\n";
                return false;
            }

            // 初始化: 默认选第一台在线机器
            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = machines[online[0]].Load();

            // 遍历所有在线机器, 找到负载最小的
            for (int i = 1; i < online_num;i++)
            {
                int curr_id = online[i];
                uint64_t curr_load = machines[curr_id].Load();

                // 更新最小负载&选中机器
                if (min_load>curr_load)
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
            for (auto iter = online.begin(); iter != online.end();iter++)
            {
                // 找到要下线的机器id
                if(*iter==which)
                {
                    machines[which].ResetLoad(); // 重置该主机负载为0
                    online.erase(iter);// 从在线列表移除
                    offline.push_back(which); // 加入离线列表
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

            LOG(LogLevel::INFO) << "所有的主机又上线啦！" << "\n";
        }

        // 调试专用: 打印在线/离线主机列表
        void ShowMachines()
        {
            mtx.lock(); // 加锁

            // 打印在线主机ID
            std::cout << "当前在线主机列表: ";
            for(auto& id:online)
            {
                std::cout << id << " ";
            }
            std::cout << std::endl;

            // 打印离线主机ID
            std::cout << "当前离线主机列表: ";
            for(auto& id : offline)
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
            Model _model; // 数据层: 提供编译、存储、数据库等后台数据能力
            View _view; // 视图层: 渲染网页、HTML页面展示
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
    };
}