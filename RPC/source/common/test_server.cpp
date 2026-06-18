#include "message.hpp"
#include "net.hpp"
#include "dispatcher.hpp"

void onRpcRequest(const rpc::BaseConnection::ptr &conn, rpc::RpcRequest::ptr &msg)
{
    std::cout << "收到了Rpc请求: " << msg->method() << std::endl;
    std::string body = msg->serialize();
    std::cout << body << std::endl;
    auto rpc_req = rpc::MessageFactory::create<rpc::RpcResponse>();
    rpc_req->setId("11111");
    rpc_req->setMType(rpc::MType::RSP_RPC);
    rpc_req->setRCode(rpc::RCode::RCODE_OK);
    rpc_req->setResult(33);
    conn->send(rpc_req);
}

void onTopicRequest(const rpc::BaseConnection::ptr &conn, rpc::TopicRequest::ptr &msg)
{
    std::cout << "收到了Topic请求: ";
    std::string body = msg->serialize();
    std::cout << body << std::endl;
    auto rpc_req = rpc::MessageFactory::create<rpc::TopicResponse>();
    rpc_req->setId("22222");
    rpc_req->setMType(rpc::MType::RSP_TOPIC);
    rpc_req->setRCode(rpc::RCode::RCODE_OK);
    conn->send(rpc_req);
}

int main()
{
    auto dispatcher = std::make_shared<rpc::Dispatcher>();
    dispatcher->registerHandler<rpc::RpcRequest>(rpc::MType::REQ_RPC, onRpcRequest); // 注册映射关系
    dispatcher->registerHandler<rpc::TopicRequest>(rpc::MType::REQ_TOPIC,onTopicRequest); // 注册映射关系

    auto server = rpc::ServerFactory::create(9090);
    auto message_cb = std::bind(&rpc::Dispatcher::onMessage, dispatcher.get(),
                                std::placeholders::_1, std::placeholders::_2);
    server->setMessageCallback(message_cb);
    server->start();
    return 0;
}