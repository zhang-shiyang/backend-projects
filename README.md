# Backend Projects

[![PulseNet CI](https://github.com/zhang-shiyang/backend-projects/actions/workflows/pulsenet-ci.yml/badge.svg)](https://github.com/zhang-shiyang/backend-projects/actions/workflows/pulsenet-ci.yml)
[![PulseRPC CI](https://github.com/zhang-shiyang/backend-projects/actions/workflows/pulserpc-ci.yml/badge.svg)](https://github.com/zhang-shiyang/backend-projects/actions/workflows/pulserpc-ci.yml)
![C++](https://img.shields.io/badge/C++-11%2F17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-Server%20Engineering-FCC624?style=flat-square&logo=linux&logoColor=black)

个人 C++ / Linux 后端核心工程项目集，聚焦**高并发网络编程、分布式 RPC 框架、配置中心与服务端系统工程**。各项目均可独立编译运行，完整文件索引见 [目录.md](目录.md)。

| 项目 | 定位 | 核心亮点 | 入口 |
| :--- | :--- | :--- | :---: |
| **`pulsenet/`** | **PulseNet** — C++11 高并发 Reactor 网络库 | 双模式（主从 Reactor / `SO_REUSEPORT` 多核分片 + 绑核）、`readv` 分散读、`EMFILE` 防忙等、高水位背压、毫秒定时、非阻塞 `TcpClient`、优雅排干、无锁 Prometheus Metrics、4MB 双缓冲异步日志（同步 RTT **9.27 万 QPS** / Pipeline **78.6 万 QPS** / 异步日志 **1,035 万条/s**） | [README](pulsenet/README.md)<br>[架构](pulsenet/docs/architecture.md)<br>[压测](pulsenet/docs/benchmark.md) |
| **`pulserpc/`** | **PulseRPC & PulseConfig** — 分布式 RPC 框架与配置中心 | **`PulseNet` / `Muduo` 双网络后端无缝切换**、C++11 强类型模板 RPC、LV 帧协议防畸形包、毫秒超时与断连零泄漏清理、I/O 与业务线程池解耦、多策略负载均衡（轮询/随机/一致性哈希）+ 智能故障转移、Pub/Sub 广播，并落地带 Web 控制台与实时热生效沙盒的 **`PulseConfig`** 分布式配置中心（**17,592 QPS / P99 1.48ms**，领先 Muduo +4.4%） | [README](pulserpc/README.md)<br>[架构](pulserpc/docs/architecture.md)<br>[压测](pulserpc/docs/benchmark.md) |
| **`oj/`** | 负载均衡式在线判题系统 | MVC 架构、多机负载调度、子进程编译运行与 CPU/内存资源隔离 | [目录.md](目录.md) |
| **`threadpool/`** | Linux 线程池组件 | 互斥锁 + 条件变量封装、任务队列调度与工作线程管理 | [目录.md](目录.md) |
