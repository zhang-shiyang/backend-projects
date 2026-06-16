#include "message.hpp"
#include "net.hpp"

void onMessage(const rpc::BaseConnection::ptr &conn, rpc::BaseMessage::ptr &msg)
{
    std::string body = msg->serialize();
    std::cout << body << std::endl;
    auto rpc_rsp = rpc::MessageFactory::create<rpc::RpcResponse>();
    rpc_rsp->setId("11111");
    rpc_rsp->setMType(rpc::MType::RSP_RPC);
    rpc_rsp->setRCode(rpc::RCode::RCODE_OK);
    rpc_rsp->setResult(33);
    conn->send(rpc_rsp);
}

int main()
{
    auto server = rpc::ServerFactory::create(9090);
    server->setMessageCallback(onMessage);
    server->start();
    return 0;
}