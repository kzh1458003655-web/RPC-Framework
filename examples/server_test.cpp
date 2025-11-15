#include <iostream>
#include "net.hpp"
#include "message.hpp"
#include "dispatcher.hpp"

using namespace rpc;

int main() {
    std::cout << "RPC服务器启动 (端口8080)" << std::endl;
    
    auto dispatcher = std::make_shared<Dispatcher>();
    
    // 注册RPC请求处理器
    dispatcher->registerHandler<RpcRequest>(MType::REQ_RPC, 
        [](const BaseConnection::ptr& conn, std::shared_ptr<RpcRequest>& req) {
            std::cout << "处理请求: " << req->method() << std::endl;
            
            auto rpc_rsp = MessageFactory::create<RpcResponse>();
            rpc_rsp->setId(req->rid());
            rpc_rsp->setMType(MType::RSP_RPC);
            
            Json::Value result;
            int a = req->params()["a"].asInt();
            int b = req->params()["b"].asInt();
            
            if (req->method() == "add") {
                result["sum"] = a + b;
                rpc_rsp->setResult(result);
                rpc_rsp->setRCode(RCode::RCODE_OK);
                std::cout << "计算结果: " << a << " + " << b << " = " << a+b << std::endl;
            } 
            else if (req->method() == "multiply") {
                result["product"] = a * b;
                rpc_rsp->setResult(result);
                rpc_rsp->setRCode(RCode::RCODE_OK);
                std::cout << "计算结果: " << a << " * " << b << " = " << a*b << std::endl;
            }
            else {
                rpc_rsp->setRCode(RCode::RCODE_INTERNAL_ERROR);
                std::cout << "未知方法: " << req->method() << std::endl;
            }
            
            conn->send(rpc_rsp);
        });
    
    auto server = ServerFactory::create(8080);
    server->setMessageCallback([dispatcher](const BaseConnection::ptr& conn, BaseMessage::ptr& msg) {
        dispatcher->onMessage(conn, msg);
    });
    
    server->start();
    return 0;
}