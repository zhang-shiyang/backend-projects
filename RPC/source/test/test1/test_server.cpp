#include "../../common/dispatcher.hpp"
#include "../../server/rpc_server.hpp"

void Add(const Json::Value& req,Json::Value& rsp)
{
    int num1 = req["num1"].asInt();
    int num2 = req["num2"].asInt();
    rsp = num1 + num2;
}

int main()
{
    std::unique_ptr<rpc::server::SDescribeFactory> desc_factory(new rpc::server::SDescribeFactory());
    desc_factory->setMethodName("Add");
    desc_factory->setParamsDesc("num1", rpc::server::VType::INTEGRAL);
    desc_factory->setParamsDesc("num2", rpc::server::VType::INTEGRAL);
    desc_factory->setReturnType(rpc::server::VType::INTEGRAL);
    desc_factory->setCallback(Add);

    rpc::server::RpcServer server(rpc::Address("127.0.0.1", 9090));
    server.registerMethod(desc_factory->build());
    server.start();
    
    return 0;
}

// #include "../../common/dispatcher.hpp"
// #include "../../server/rpc_router.hpp"

// void Add(const Json::Value& req,Json::Value& rsp)
// {
//     int num1 = req["num1"].asInt();
//     int num2 = req["num2"].asInt();
//     rsp = num1 + num2;
// }

// int main()
// {
//     auto router = std::make_shared<rpc::server::RpcRouter>();
//     std::unique_ptr<rpc::server::SDescribeFactory> desc_factory(new rpc::server::SDescribeFactory());
//     desc_factory->setMethodName("Add");
//     desc_factory->setParamsDesc("num1", rpc::server::VType::INTEGRAL);
//     desc_factory->setReturnType(rpc::server::VType::INTEGRAL);
//     desc_factory->setCallback(Add);
//     router->registerMethod(desc_factory->build());

//     auto cb = std::bind(&rpc::server::RpcRouter::onRpcRequest, router.get(), std::placeholders::_1, std::placeholders::_2);
//     auto dispatcher = std::make_shared<rpc::Dispatcher>();
//     dispatcher->registerHandler<rpc::RpcRequest>(rpc::MType::REQ_RPC, cb);

//     auto server = rpc::ServerFactory::create(9090);
//     auto message_cb = std::bind(&rpc::Dispatcher::onMessage, dispatcher.get(), std::placeholders::_1, std::placeholders::_2);
//     server->setMessageCallback(message_cb);
//     server->start();

//     return 0;
// }