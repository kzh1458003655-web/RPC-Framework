#include <iostream>
#include <thread>
#include <chrono>
#include "net.hpp"
#include "message.hpp"
#include "detail.hpp"
#include "dispatcher.hpp"

using namespace rpc;

int main() {
    std::cout << "RPC客户端启动" << std::endl;
    
    try {
        auto client = ClientFactory::create("127.0.0.1", 8080);
        client->connect();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // 测试加法
        std::cout<<"测试加法"<<std::endl;
        auto req1 = std::make_shared<RpcRequest>();
        req1->setId(UUID::uuid());
        req1->setMethod("add");
        Json::Value params1;
        params1["a"] = 10;
        params1["b"] = 20;
        req1->setParams(params1);
        client->send(req1);
        
        // 测试乘法
        std::cout<<"测试乘法"<<std::endl;
        auto req2 = std::make_shared<RpcRequest>();
        req2->setId(UUID::uuid());
        req2->setMethod("multiply");
        Json::Value params2;
        params2["a"] = 5;
        params2["b"] = 6;
        req2->setParams(params2);
        client->send(req2);
        
        // 测试粘包处理 - 快速连续发送
        std::cout<<"测试粘包处理 - 快速连续发送"<<std::endl;
        for(int i = 0; i < 3; i++) {
            auto req = std::make_shared<RpcRequest>();
            req->setId(UUID::uuid());
            req->setMethod("add");
            Json::Value params;
            params["a"] = i;
            params["b"] = i * 10;
            req->setParams(params);
            client->send(req);
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }

        // 测试未知请求
        std::cout<<"测试未知请求,测试后断开连接"<<std::endl;
        auto req3 = std::make_shared<RpcRequest>();
        req3->setId(UUID::uuid());
        req3->setMethod("unknown_method");
        Json::Value params3;
        params3["a"] = 1;
        params3["b"] = 2;
        req3->setParams(params3);
        client->send(req3);
        
        
    } catch (const std::exception& e) {
        std::cout << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}