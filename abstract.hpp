#pragma once

#include <memory>
#include <functional>
#include "fields.hpp" // 包含 MType, RCode 等定义
#include "detail.hpp"

namespace rpc { // RPC框架的命名空间

    // --- 抽象消息基类 ---
    class BaseMessage {
    public:
        using ptr = std::shared_ptr<BaseMessage>;
        virtual ~BaseMessage(){}
        
        // 设置消息ID（请求ID），用于匹配请求和响应
        virtual void setId(const std::string &id) {
            _rid = id;
        }
        // 获取消息ID
        virtual std::string rid() { return _rid; }
        
        // 设置消息类型（请求或响应）
        virtual void setMType(MType mtype) {
            _mtype = mtype;
        }
        // 获取消息类型
        virtual MType mtype() { return _mtype; }
        
        // 将消息对象序列化为可传输的字符串或字节流 (纯虚函数)
        virtual std::string serialize() = 0;
        // 将接收到的字符串或字节流反序列化为消息对象 (纯虚函数)
        virtual bool unserialize(const std::string &msg) = 0;
        // 检查消息的完整性和有效性 (纯虚函数)
        virtual bool check() = 0;

    private:
        MType _mtype;     // 消息类型
        std::string _rid; // 请求ID
    };

    // --- 抽象缓冲区基类 ---
    class BaseBuffer {
    public:
        using ptr = std::shared_ptr<BaseBuffer>;
        // 获取当前可读的字节大小 (纯虚函数)
        virtual size_t readableSize() = 0;
        // 预览缓冲区头部的一个32位整数（不移动读指针） (纯虚函数)
        virtual int32_t peekInt32() = 0;
        // 移动读指针，跳过一个32位整数 (纯虚函数)
        virtual void retrieveInt32() = 0;
        // 读取缓冲区头部的一个32位整数，并移动读指针 (纯虚函数)
        virtual int32_t readInt32() = 0;
        // 读取指定长度的字符串，并移动读指针 (纯虚函数)
        virtual std::string retrieveAsString(size_t len) = 0;
    };

    // --- 抽象协议基类 ---
    class BaseProtocol {
    public:
        using ptr = std::shared_ptr<BaseProtocol>;
        // 判断缓冲区中的数据是否足以解析出一个完整的消息 (纯虚函数)
        virtual bool canProcessed(const BaseBuffer::ptr &buf) = 0;
        // 从缓冲区中解析出一个完整的消息 (纯虚函数)
        virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) = 0;
        // 将消息序列化为协议格式的字符串或字节流 (纯虚函数)
        virtual std::string serialize(const BaseMessage::ptr &msg) = 0;
    };

    // --- 抽象连接基类 ---
    class BaseConnection {
    public:
        using ptr = std::shared_ptr<BaseConnection>;
        // 发送消息 (纯虚函数)
        virtual void send(const BaseMessage::ptr &msg) = 0;
        // 关闭连接 (纯虚函数)
        virtual void shutdown() = 0;
        // 检查连接是否处于活动状态 (纯虚函数)
        virtual bool connected() = 0;
    };

    // --- 回调函数类型定义 ---
    using ConnectionCallback = std::function<void(const BaseConnection::ptr&)>; // 连接建立/断开回调
    using CloseCallback = std::function<void(const BaseConnection::ptr&)>;      // 连接关闭回调
    using MessageCallback = std::function<void(const BaseConnection::ptr&, BaseMessage::ptr&)>; // 收到消息回调

    // --- 抽象服务器基类 ---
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

    // --- 抽象客户端基类 ---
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
        // 建立连接 (纯虚函数)
        virtual void connect() = 0;
        // 关闭连接 (纯虚函数)
        virtual void shutdown() = 0;
        // 发送消息 (纯虚函数)
        virtual bool send(const BaseMessage::ptr&) = 0;
        // 获取连接对象 (纯虚函数)
        virtual BaseConnection::ptr connection() = 0;
        // 检查是否已连接 (纯虚函数)
        virtual bool connected() = 0;
    protected:
        ConnectionCallback _cb_connection; // 连接回调
        CloseCallback _cb_close;           // 关闭回调
        MessageCallback _cb_message;       // 消息回调
    };
}