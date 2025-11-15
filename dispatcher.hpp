#pragma once
#include "net.hpp"
#include "message.hpp"

namespace rpc {
    // 回调基类：定义统一的消息处理接口
    class Callback {
    public:
        using ptr = std::shared_ptr<Callback>;
        // 纯虚函数：处理消息的通用接口
        virtual void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) = 0;
    };

    // 模板化的具体回调类：实现类型安全的消息处理
    template<typename T>
    class CallbackT : public Callback {
    public:
        using ptr = std::shared_ptr<CallbackT<T>>;
        // 定义具体的消息回调类型：接收连接和特定类型的消息
        using MessageCallback = std::function<void(const BaseConnection::ptr &conn, std::shared_ptr<T> &msg)>;
        
        // 构造函数：接收具体的消息处理器
        CallbackT(const MessageCallback &handler) : _handler(handler) { }
        
        // 实现基类的消息处理接口
        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) override {
            // 安全地将基类消息指针转换为具体的消息类型
            auto type_msg = std::dynamic_pointer_cast<T>(msg);
            // 如果转换成功，调用具体的消息处理器
            _handler(conn, type_msg);
        }
        
    private:
        // 存储具体的消息处理函数
        MessageCallback _handler;
    };

    // 消息分发器：根据消息类型将消息路由到对应的处理器
    class Dispatcher {
    public:
        using ptr = std::shared_ptr<Dispatcher>;
        
        // 注册消息处理器：将消息类型与具体的处理函数绑定
        template<typename T>
        void registerHandler(MType mtype, const typename CallbackT<T>::MessageCallback &handler) {
            std::unique_lock<std::mutex> lock(_mutex);
            // 创建类型安全的回调包装器
            auto cb = std::make_shared<CallbackT<T>>(handler);
            // 将消息类型与回调处理器关联存储
            _handlers.insert(std::make_pair(mtype, cb));
        }
        
        // 消息分发入口：接收到的所有消息都通过此方法分发
        void onMessage(const BaseConnection::ptr &conn, BaseMessage::ptr &msg) {
            // 根据消息类型查找对应的处理器
            std::unique_lock<std::mutex> lock(_mutex);
            auto it = _handlers.find(msg->mtype());
            if (it != _handlers.end()) {
                // 找到处理器，调用其onMessage方法（内部会进行类型转换和具体处理）
                return it->second->onMessage(conn, msg);
            }
            
            // 没有找到对应消息类型的处理器
            // 注：由于客户端和服务端都是我们自己设计的，理论上不应该出现这种情况
            ELOG("收到未知类型的消息: %d！", msg->mtype());
            conn->shutdown();  // 关闭连接，防止恶意或错误消息
        }
        
    private:
        std::mutex _mutex;  // 保护handlers映射的线程安全
        // 消息类型到回调处理器的映射表
        std::unordered_map<MType, Callback::ptr> _handlers;
    };
}