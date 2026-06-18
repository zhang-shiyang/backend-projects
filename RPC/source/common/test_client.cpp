#include "message.hpp"
#include "net.hpp"
#include "dispatcher.hpp"
#include <thread>

void onRpcResponse(const rpc::BaseConnection::ptr &conn, rpc::RpcResponse::ptr &msg)
{
    std::cout << "收到了Rpc响应: ";
    std::string body = msg->serialize();
    std::cout << body << std::endl;
}

void onTopicResponse(const rpc::BaseConnection::ptr &conn, rpc::TopicResponse::ptr &msg)
{
    std::cout << "收到了Topic响应: ";
    std::string body = msg->serialize();
    std::cout << body << std::endl;
}

int main()
{
    auto dispatcher = std::make_shared<rpc::Dispatcher>();
    dispatcher->registerHandler<rpc::RpcResponse>(rpc::MType::RSP_RPC, onRpcResponse);       // 注册映射关系
    dispatcher->registerHandler<rpc::TopicResponse>(rpc::MType::REQ_TOPIC, onTopicResponse); // 注册映射关系

    auto client = rpc::ClientFactory::create("127.0.0.1", 9090);
    auto message_cb = std::bind(&rpc::Dispatcher::onMessage, dispatcher.get(),
                                std::placeholders::_1, std::placeholders::_2);
    client->setMessageCallback(message_cb);
    client->connect();
    auto rpc_req = rpc::MessageFactory::create<rpc::RpcRequest>();
    rpc_req->setId("1111");
    rpc_req->setMType(rpc::MType::REQ_RPC);
    rpc_req->setMethod("Add");
    Json::Value param;
    param["num1"] = 11;
    param["num2"] = 22;
    rpc_req->setParams(param);
    client->send(rpc_req);
    std::this_thread::sleep_for(std::chrono::seconds(10));
    client->shutdown();

    return 0;
}