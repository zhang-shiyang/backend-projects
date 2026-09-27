# reactor-net

一个用 C++11 写的 Reactor 网络库。主线程负责接受连接，每个工作线程跑自己的事件循环，业务通过回调处理已读入缓冲区的数据。Echo 和 HTTP 是建在这套库上的两个示例。

代码依赖 Linux 的 `epoll`、`eventfd`、`timerfd`，在 Linux 上用 `g++` 和 `pthread` 编译。

## 结构

```text
EchoServer / HttpServer
        │
     TcpServer              监听、连接表、回调、非活跃连接超时
        │
 Acceptor + LoopThreadPool
        │
 EventLoop                  一个线程一个循环
   ├─ Poller                epoll
   ├─ eventfd               把其他线程的任务唤醒到本循环执行
   └─ TimerWheel            timerfd + 时间轮
        │
 Connection
   ├─ Socket + Channel
   ├─ 输入 / 输出 Buffer
   └─ Any                   挂在连接上的协议上下文
```

新连接由主循环上的 `Acceptor` 接入，再交给线程池里的下一个 `EventLoop`。`Connection` 在所属循环里读写，读到的数据放进输入 `Buffer`，由用户设置的消息回调取走。要发出去的数据先写入输出 `Buffer`，可写时再发送。

空闲连接可以用时间轮回收。HTTP 把解析状态放在连接的 `Any` 里，一条连接上可以连续处理多个请求。

## 目录

| 路径 | 内容 |
|---|---|
| `source/server.hpp` | 网络库，头文件实现 |
| `source/echo/` | 回显服务器，端口 8500 |
| `source/http/` | HTTP 服务器：请求解析、正则路由、静态文件，端口 8085 |
| `source/http/wwwroot/` | 静态资源根目录 |
| `test/client1.cpp`–`client6.cpp` | 对着 HTTP 服务器的手工测试 |
| `image/` | 模块关系图 |

## 编译和运行

Echo：

```bash
cd source/echo
make
./main
```

它监听 `8500`。收到数据后原样发回，然后关闭连接。10 秒没有通信的连接会被释放。

HTTP：

```bash
cd source/http
make
./main
```

它监听 `8085`，工作线程 3 个，静态文件目录是当前目录下的 `wwwroot/`。示例里注册了这些路由：

| 方法 | 路径 | 行为 |
|---|---|---|
| GET | `/hello` | 把解析后的请求原文作为正文返回 |
| POST | `/login` | 同上，页面表单提交到这里 |
| PUT | `/1234.txt` | 把正文写到 `wwwroot/1234.txt` |
| DELETE | `/1234.txt` | 把解析后的请求原文作为正文返回 |

浏览器打开 `http://127.0.0.1:8085/` 会读到 `wwwroot/index.html`。没有匹配到路由、又不是静态文件时，返回对应的错误页。

测试客户端在 `test/`：

```bash
cd test
make
```

先启动 HTTP 服务器，再运行客户端。

| 程序 | 在测什么 |
|---|---|
| `client1` | 长连接，每隔 3 秒发一次请求 |
| `client2` | 发完一次后不再通信，等待服务器超时关闭 |
| `client3` | `Content-Length` 大于实际正文，请求不完整 |
| `client4` | 多个连接同时发送，观察业务耗时对其他连接的影响 |
| `client5` | 一次发送多条完整请求 |
| `client6` | 用 PUT 上传文件。运行前要在 `test/` 下放一个 `hello.txt` |

## 写一个自己的服务

包含 `source/server.hpp`，设置回调后调用 `Start()`。回调运行在该连接所属的事件循环线程里。

```cpp
#include "server.hpp"

void OnMessage(const PtrConnection &conn, Buffer *buf) {
    conn->Send(buf->ReadPosition(), buf->ReadAbleSize());
    buf->MoveReadOffset(buf->ReadAbleSize());
}

int main() {
    TcpServer server(8500);
    server.SetThreadCount(2);
    server.EnableInactiveRelease(10);
    server.SetMessageCallback(OnMessage);
    server.Start();
}
```

```bash
g++ -std=c++11 main.cc -o main -lpthread
```

HTTP 服务包含 `source/http/http.hpp`。路由参数是正则表达式，`std::regex_match` 要求整段路径匹配。处理函数签名是 `void(const HttpRequest &, HttpResponse *)`，用 `SetContent` 填写正文。调用 `Listen()` 后进入事件循环，函数不返回。
