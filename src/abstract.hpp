#pragma once

#include <memory>
#include <functional>
#include "fields.hpp" // 包含 MType, RCode 等定义
#include "detail.hpp"

namespace rpc { // RPC框架的命名空间

    class BaseMessage {
    public:
        using ptr = std::shared_ptr<BaseMessage>;
        virtual ~BaseMessage(){}
        
        // 设置消息ID
        virtual void setId(const std::string &id) {
            _rid = id;
        }
        // 获取消息ID
        virtual std::string rid() { return _rid; }
        
        // 设置消息类型
        virtual void setMType(MType mtype) {
            _mtype = mtype;
        }
        // 获取消息类型
        virtual MType mtype() { return _mtype; }
        
        // 序列化
        virtual std::string serialize() = 0;
        // 反序列化
        virtual bool unserialize(const std::string &msg) = 0;
        // 检查消息
        virtual bool check() = 0;

    private:
        MType _mtype;     // 消息类型
        std::string _rid; // 请求ID
    };

    class BaseBuffer {
    public:
        using ptr = std::shared_ptr<BaseBuffer>;
        // 获取可读的字节大小
        virtual size_t readableSize() = 0;
        // 预览缓冲区头部的一个32位整数(不移动指针)
        virtual int32_t peekInt32() = 0;
        // 移动读指针，跳过一个32位整数
        virtual void retrieveInt32() = 0;
        // 读取缓冲区头部的一个32位整数，并移动读指针
        virtual int32_t readInt32() = 0;
        // 读取指定长度的字符串，并移动读指针
        virtual std::string retrieveAsString(size_t len) = 0;
    };

    class BaseProtocol {
    public:
        using ptr = std::shared_ptr<BaseProtocol>;
        // 判断缓冲区中的数据是否足以解析出一个完整的消息
        virtual bool canProcessed(const BaseBuffer::ptr &buf) = 0;
        // 从缓冲区中解析出一个完整的消息 
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) = 0;
        // 将消息序列化为协议格式
        virtual std::string serialize(const BaseMessage::ptr &msg) = 0;
    };

    class BaseConnection {
    public:
        using ptr = std::shared_ptr<BaseConnection>;
        // 发送消息
        virtual void send(const BaseMessage::ptr &msg) = 0;
        // 关闭连接
        virtual void shutdown() = 0;
        // 检查连接是否处于活动状态
        virtual bool connected() = 0;
    };

    // 回调函数定义
    using ConnectionCallback = std::function<void(const BaseConnection::ptr&)>; // 连接建立/断开回调
    using CloseCallback = std::function<void(const BaseConnection::ptr&)>;      // 连接关闭回调
    using MessageCallback = std::function<void(const BaseConnection::ptr&, BaseMessage::ptr&)>; // 收到消息回调

    class BaseServer {
    public:
        using ptr = std::shared_ptr<BaseServer>;
        // 设置连接回调函数
        virtual void setConnectionCallback(const ConnectionCallback& cb) {
            _cb_connection = cb;
        }
        // 设置关闭回调函数
        virtual void setCloseCallback(const CloseCallback& cb) {
            _cb_close = cb;
        }
        // 设置消息处理回调函数
        virtual void setMessageCallback(const MessageCallback& cb) {
            _cb_message = cb;
        }
        // 启动服务器监听 (纯虚函数)
        virtual void start() = 0;
    protected:
        ConnectionCallback _cb_connection; // 连接回调
        CloseCallback _cb_close;           // 关闭回调
        MessageCallback _cb_message;       // 消息回调
    };

    class BaseClient {
    public:
        using ptr = std::shared_ptr<BaseClient>;
        // 设置连接回调函数
        virtual void setConnectionCallback(const ConnectionCallback& cb) {
            _cb_connection = cb;
        }
        // 设置关闭回调函数
        virtual void setCloseCallback(const CloseCallback& cb) {
            _cb_close = cb;
        }
        // 设置消息处理回调函数
        virtual void setMessageCallback(const MessageCallback& cb) {
            _cb_message = cb;
        }
        // 建立连接 
        virtual void connect() = 0;
        // 关闭连接 
        virtual void shutdown() = 0;
        // 发送消息 
        virtual bool send(const BaseMessage::ptr&) = 0;
        // 获取连接对象 
        virtual BaseConnection::ptr connection() = 0;
        // 检查是否已连接 
        virtual bool connected() = 0;
    protected:
        ConnectionCallback _cb_connection; // 连接回调
        CloseCallback _cb_close;           // 关闭回调
        MessageCallback _cb_message;       // 消息回调
    };
}