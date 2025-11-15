#pragma once

// --- Muduo网络库核心头文件 ---
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/Buffer.h>
#include <muduo/base/CountDownLatch.h>
#include <muduo/net/EventLoopThread.h>
#include <muduo/net/TcpClient.h>

// --- RPC框架内部核心头文件 ---
#include "detail.hpp"
#include "fields.hpp" // 包含如 MType, lenFieldsLength 等常量
#include "abstract.hpp" // 包含 BaseBuffer, BaseProtocol 等抽象基类
#include "message.hpp" // 包含 BaseMessage 和 MessageFactory

// 引入标准库需要的头文件 (为保持完整项目依赖一致性而引入)
#include <mutex>
#include <unordered_map>


namespace rpc {

    // -------------------------------------------------------------------------
    // 1. MuduoBuffer 适配器
    //    作用：将 muduo::net::Buffer 封装成我们抽象的 BaseBuffer 接口。
    // -------------------------------------------------------------------------
    class MuduoBuffer : public BaseBuffer {
        public:
            // 使用智能指针别名，指向自身类型
            using ptr = std::shared_ptr<MuduoBuffer>;

            // 构造函数，传入 muduo 库的 Buffer 指针
            MuduoBuffer(muduo::net::Buffer *buf):_buf(buf){}

            // 获取当前缓冲区可读字节数
            virtual size_t readableSize() override {
                return _buf->readableBytes();
            }

            // 预览缓冲区头部的一个32位整数（不移动读指针），会进行网络字节序转换
            virtual int32_t peekInt32() override {
                // muduo库是一个网络库，从缓冲区取出一个4字节整形，会进行网络字节序的转换
                return _buf->peekInt32();
            }

            // 移动读指针，跳过一个32位整数
            virtual void retrieveInt32() override {
                return _buf->retrieveInt32();
            }

            // 读取缓冲区头部的一个32位整数，并移动读指针
            virtual int32_t readInt32() override {
                return _buf->readInt32();
            }

            // 读取指定长度的字符串，并移动读指针
            virtual std::string retrieveAsString(size_t len) override {
                return _buf->retrieveAsString(len);
            }

        private:
            // 指向底层的 muduo::net::Buffer
            muduo::net::Buffer *_buf;
    };

    // -------------------------------------------------------------------------
    // 2. BufferFactory 工厂
    //    作用：创建 MuduoBuffer 对象，返回 BaseBuffer::ptr 抽象指针。
    // -------------------------------------------------------------------------
    class BufferFactory {
        public:
            template<typename ...Args>
            // 使用可变参数模板实现泛型创建
            static BaseBuffer::ptr create(Args&& ...args) {
                // 转发所有参数给 MuduoBuffer 的构造函数
                return std::make_shared<MuduoBuffer>(std::forward<Args>(args)...);
            }
    };

    // -------------------------------------------------------------------------
    // 3. LVProtocol 协议实现 (Length-Value 协议)
    //    格式：|--Len(4B)--|--mtype(4B)--|--idlen(4B)--|--id--|--body--|
    // -------------------------------------------------------------------------
    class LVProtocol : public BaseProtocol {
        public:
            // |--Len--|--VALUE--|
            // |--Len--|--mtype--|--idlen--|--id--|--body--|
            using ptr = std::shared_ptr<LVProtocol>;

            // 检查缓冲区中的数据量是否足够处理一条完整的消息
            virtual bool canProcessed(const BaseBuffer::ptr &buf) override {
                // 1. 至少要有总长度字段（4字节）
                if (buf->readableSize() < lenFieldsLength) {
                    return false;
                }
                
                // 2. 预览总长度（会自动进行网络字节序转换）
                int32_t total_len = buf->peekInt32();
                
                // 3. 检查剩余数据是否足够：总长度字段本身大小 + 消息体部分的长度
                if (buf->readableSize() < (total_len + lenFieldsLength)) {
                    return false;
                }
                
                return true;
            }

            // 从缓冲区中解析一条完整的消息，并构造出 BaseMessage 对象
            virtual bool onMessage(const BaseBuffer::ptr &buf, BaseMessage::ptr &msg) override {
                // 默认调用 onMessage 时，数据已足够
                int32_t total_len = buf->readInt32(); // 1. 读取并丢弃总长度字段
                MType mtype = (MType)buf->readInt32(); // 2. 读取消息类型
                int32_t idlen = buf->readInt32(); // 3. 读取 ID 长度
                
                // 4. 计算消息正文（body）的实际长度：总消息体长度 - ID 长度 - mtype字段长度 - idlen字段长度
                int32_t body_len = total_len - idlen - idlenFieldsLength - mtypeFieldsLength;
                
                std::string id = buf->retrieveAsString(idlen); // 5. 读取 ID (使用 idlen 长度)
                std::string body = buf->retrieveAsString(body_len); // 6. 读取消息正文 (Body)
                
                // 7. 使用工厂创建消息对象
                msg = MessageFactory::create(mtype);
                if (msg.get() == nullptr) {
                    ELOG("消息类型错误，构造消息对象失败！");
                    return false;
                }
                
                // 8. 反序列化消息正文
                bool ret = msg->unserialize(body);
                if (ret == false) {
                    ELOG("消息正文反序列化失败！");
                    return false;
                }
                
                // 9. 设置消息的元数据
                msg->setId(id);
                msg->setMType(mtype); 
                
                return true;
            }

            // 将 BaseMessage 对象序列化成协议格式的字节流
            virtual std::string serialize(const BaseMessage::ptr &msg) override {
                // 结构: |--Len--|--mtype--|--idlen--|--id--|--body--|
                
                std::string body = msg->serialize(); // 1. 序列化消息正文
                std::string id = msg->rid(); // 2. 获取请求/响应ID (使用 rid() 方法)
                
                // 3. 将主机字节序转换为网络字节序
                auto mtype = htonl((int32_t)msg->mtype());
                int32_t idlen = htonl(id.size()); // ID 长度
                
                // 4. 计算总消息体长度（主机字节序 h_total_len）
                int32_t h_total_len = mtypeFieldsLength + idlenFieldsLength + id.size() + body.size();
                
                // 5. 将总长度转换为网络字节序 n_total_len
                int32_t n_total_len = htonl(h_total_len);
                
                std::string result;
                result.reserve(h_total_len + lenFieldsLength); // 预留空间：总长度字段 + 消息体
                
                // 6. 依次追加到结果字符串
                result.append((char*)&n_total_len, lenFieldsLength); // 总长度 (网络序)
                result.append((char*)&mtype, mtypeFieldsLength); // 消息类型 (网络序)
                result.append((char*)&idlen, idlenFieldsLength); // ID 长度 (网络序)
                result.append(id); // ID 字符串
                result.append(body); // 消息正文
                
                return result; // 返回完整的序列化字节流
            }

        private:
            // 协议字段的长度常量（4字节），作为私有成员
            const size_t lenFieldsLength = 4;
            const size_t mtypeFieldsLength = 4;
            const size_t idlenFieldsLength = 4;
    };
    
    // -------------------------------------------------------------------------
    // 4. ProtocolFactory 工厂
    //    作用：创建 LVProtocol 协议对象。
    // -------------------------------------------------------------------------
    class ProtocolFactory {
        public:
            template<typename ...Args>
            // 创建 LVProtocol 实例，并确保参数正确转发
            static BaseProtocol::ptr create(Args&& ...args) {
                return std::make_shared<LVProtocol>(std::forward<Args>(args)...);
            }
    };

    // -------------------------------------------------------------------------
    // 5. MuduoConnection 连接适配器
    // -------------------------------------------------------------------------
    class MuduoConnection : public BaseConnection {
        public:
            // 自身智能指针类型别名
            using ptr = std::shared_ptr<MuduoConnection>;

            // 构造函数：初始化协议和底层连接，并存入上下文
            MuduoConnection(const muduo::net::TcpConnectionPtr &conn,
                const BaseProtocol::ptr &protocol) : 
                _protocol(protocol), _conn(conn) {}

            // 发送消息：序列化后通过底层连接发送
            virtual void send(const BaseMessage::ptr &msg) override {
                std::string body = _protocol->serialize(msg);
                _conn->send(body);
            }

            // 关闭连接 (注意：方法名可能与BaseConnection的close()不匹配)
            virtual void shutdown() override {
                _conn->shutdown();
            }

            // 获取连接状态 (注意：返回类型可能与BaseConnection的state()不匹配)
            virtual bool connected() override {
                return _conn->connected();
            }

        private:
            // 协议实例
            BaseProtocol::ptr _protocol;
            // 底层Muduo TcpConnection
            muduo::net::TcpConnectionPtr _conn;
    };

    // -------------------------------------------------------------------------
    // 6. ConnectionFactory 工厂
    // -------------------------------------------------------------------------
    class ConnectionFactory {
        public:
            template<typename ...Args>
            // 创建 MuduoConnection 实例
            static BaseConnection::ptr create(Args&& ...args) {
                return std::make_shared<MuduoConnection>(std::forward<Args>(args)...);
            }
    };

    class MuduoServer : public BaseServer {
      public:
        using ptr = std::shared_ptr<MuduoServer>;

        // 构造函数：初始化服务器组件
        MuduoServer(int port)
            : // 初始化 Muduo TcpServer：绑定 EventLoop、监听地址(0.0.0.0:port)
              _server(&_baseloop, muduo::net::InetAddress("0.0.0.0", port), "MuduoServer", muduo::net::TcpServer::kReusePort),
              // 初始化协议解析器（使用工厂创建 LVProtocol 实例）
              _protocol(ProtocolFactory::create()) {}

        // 启动服务：设置回调并进入事件循环
        virtual void start() {
            // 绑定连接建立/断开回调函数
            _server.setConnectionCallback(std::bind(&MuduoServer::onConnection, this, std::placeholders::_1));

            // 绑定消息到达回调函数
            _server.setMessageCallback(
                std::bind(&MuduoServer::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

            _server.start();  // 开始监听端口
            _baseloop.loop(); // 启动 EventLoop，阻塞当前线程
        }

      private:
        // **连接状态变化回调** (连接建立或断开)
        void onConnection(const muduo::net::TcpConnectionPtr &conn) {
            BaseConnection::ptr muduo_conn; // 声明在外部，保证作用域一致

            if (conn->connected()) {
                std::cout << "连接建立!" << std::endl;
                muduo_conn = ConnectionFactory::create(conn, _protocol); // 创建上层连接对象

                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    _conns.insert(std::make_pair(conn, muduo_conn)); // 加锁存入连接映射表
                }

                if (_cb_connection) {
                    _cb_connection(muduo_conn); // 通知上层业务逻辑
                }
            } else {
                std::cout << "连接断开!" << std::endl;
                {
                    std::unique_lock<std::mutex> lock(_mutex);
                    auto it = _conns.find(conn);
                    if (it == _conns.end()) {
                        return; // 连接已移除，安全返回
                    }
                    muduo_conn = it->second; // 取出上层连接对象
                    _conns.erase(conn);      // 从映射表中移除（触发智能指针释放）
                }

                if (_cb_close)
                    _cb_close(muduo_conn); // 通知上层连接关闭
            }
        }

        // **消息到达回调** (处理数据和粘包)
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp) {
            auto base_buf = BufferFactory::create(buf); // 封装 Muduo Buffer
            BaseConnection::ptr base_conn;

            // **锁保护**：确保在处理消息时 _conns 不被修改
            std::unique_lock<std::mutex> lock(_mutex);

            auto it = _conns.find(conn);
            if (it == _conns.end()) {
                conn->shutdown(); // 连接不存在，关闭连接
                return;
            }
            base_conn = it->second; // 找到对应的上层连接对象

            while (true) {
                // 循环处理粘包/拆包，检查缓冲区中是否有完整消息
                if (_protocol->canProcessed(base_buf) == false) {

                    // 缓冲区数据过多，判定为恶意或错误数据，关闭连接
                    if (base_buf->readableSize() > maxDataSize) {
                        conn->shutdown();
                        // ELOG 是自定义的错误日志宏
                        ELOG("缓冲区中数据过大!");
                        return;
                    }
                    break; // 没有完整消息，等待下次数据到达
                }
                BaseMessage::ptr msg;
                // 反序列化：从缓冲区读取消息并填充到 msg 对象
                bool ret = _protocol->onMessage(base_buf, msg);

                if (ret == false) {
                    conn->shutdown(); // 解析失败，关闭连接
                    ELOG("缓冲区中数据错误!");
                    return;
                }
                // 消息处理：调用上层注册的消息处理回调
                if (_cb_message)
                    _cb_message(base_conn, msg);
            }
        }

      private:
        const size_t maxDataSize = (1 << 16); // 最大消息限制 (64KB)
        BaseProtocol::ptr _protocol;          // 协议解析器
        muduo::net::EventLoop _baseloop;      // EventLoop 事件循环
        muduo::net::TcpServer _server;        // Muduo 服务器对象
        std::mutex _mutex;                    // 连接映射表的互斥锁
        // 连接映射表：Key为底层连接，Value为上层抽象连接
        std::unordered_map<muduo::net::TcpConnectionPtr, BaseConnection::ptr> _conns;
    };

    class ServerFactory {
      public:
        template <typename... Args> static BaseServer::ptr create(Args &&...args) {
            // 创建 MuduoServer 实例，并向上转型为 BaseServer::ptr
            return std::make_shared<MuduoServer>(std::forward<Args>(args)...);
        }
    };

    class MuduoClient : public BaseClient {
      public:
        // 类型别名，表示 MuduoClient 的共享指针
        using ptr = std::shared_ptr<MuduoClient>;

        /**
         * @brief 构造函数：初始化客户端。
         * @param sip 服务器 IP 地址
         * @param port 服务器端口号
         */
        MuduoClient(const std::string &sip, int port)
            : // 初始化协议解析器
              _protocol(ProtocolFactory::create()),
              // 启动 IO 线程，并获取 EventLoop
              _baseloop(_loopthread.startLoop()),
              // 初始化计数器，用于在连接成功前阻塞主线程
              _downlatch(1),
              // 初始化 muduo TcpClient
              _client(_baseloop, muduo::net::InetAddress(sip, port), "MuduoClient") {}

        // 设置连接建立/断开回调函数
        virtual void setConnectionCallback(const ConnectionCallback &cb) override { _cb_connection = cb; }
        // 设置连接关闭回调函数
        virtual void setCloseCallback(const CloseCallback &cb) override { _cb_close = cb; }

        // 设置消息处理回调函数
        virtual void setMessageCallback(const MessageCallback &cb) override { _cb_message = cb; }

        /**
         * @brief 建立到服务器的连接。
         * * 设置 muduo 回调，发起连接，并阻塞等待连接成功。
         */
        virtual void connect() override {
            // 绑定 muduo 连接事件到内部 onConnection 方法
            _client.setConnectionCallback(std::bind(&MuduoClient::onConnection, this, std::placeholders::_1));
            // 绑定 muduo 消息事件到内部 onMessage 方法
            _client.setMessageCallback(
                std::bind(&MuduoClient::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

            // 发起异步连接
            _client.connect();
            // 阻塞主线程，直到 onConnection 中 countDown() 被调用
            _downlatch.wait();
        }

        /**
         * @brief 关闭连接。
         */
        virtual void shutdown() override {
            // Muduo 的 disconnect() 是 void 返回值
            _client.disconnect();
        }

        /**
         * @brief 发送消息。
         * @param msg 要发送的消息对象
         * @return bool 成功返回 true，失败返回 false
         */
        virtual bool send(const BaseMessage::ptr &msg) override {
            // 检查连接状态（已修复：将 connect() 改为 connected()）
            if (connected() == false) {
                ELOG("连接已断开!");
                return false;
            }
            // 使用封装好的 BaseConnection 发送消息
            _conn->send(msg);
            return true;
        }

        /**
         * @brief 获取当前连接的封装对象。
         */
        virtual BaseConnection::ptr connection() override { return _conn; }

        /**
         * @brief 检查当前是否处于连接状态。
         */
        virtual bool connected() override {
            // 检查封装对象是否存在且其底层连接是否激活
            return (_conn && _conn->connected());
        }

      private:
        /**
         * @brief muduo 连接回调函数（连接建立或断开时触发）。
         */
        void onConnection(const muduo::net::TcpConnectionPtr &conn) {
            if (conn->connected()) {
                std::cout << "连接建立" << std::endl;
                // 连接成功，释放等待线程
                _downlatch.countDown();
                // 封装 muduo 连接为 BaseConnection
                _conn = ConnectionFactory::create(conn, _protocol);
                if(_cb_connection){
                    _cb_connection(_conn);
                }
            } else {
                std::cout << "连接断开" << std::endl;
                // 连接断开，重置连接指针
                _conn.reset();
                if(_cb_close){
                    _cb_close(_conn);
                }
            }
        }

        /**
         * @brief muduo 消息回调函数，处理收到的数据。
         */
        void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp) {
            auto base_buf = BufferFactory::create(buf); // 封装 Muduo Buffer
            while (true) {
                // 检查缓冲区中是否有完整消息（处理粘包/拆包）
                if (_protocol->canProcessed(base_buf) == false) {

                    // 缓冲区数据过大，关闭连接
                    if (base_buf->readableSize() > maxDataSize) {
                        conn->shutdown();
                        ELOG("缓冲区中数据过大!");
                        return;
                    }
                    break; // 没有完整消息，等待下次数据到达
                }

                BaseMessage::ptr msg;
                // 从缓冲区读取消息并填充到 msg 对象
                bool ret = _protocol->onMessage(base_buf, msg);

                if (ret == false) {
                    conn->shutdown(); // 解析失败，关闭连接
                    ELOG("缓冲区中数据错误!");
                    return;
                }

                // 调用上层注册的消息处理回调
                if (_cb_message)
                    _cb_message(_conn, msg);
            }
        }

      private:
        // 最大数据包大小限制 (64KB)
        const size_t maxDataSize = (1 << 16);
        // 协议解析器
        BaseProtocol::ptr _protocol;
        // 当前连接的封装对象
        BaseConnection::ptr _conn;
        // 连接建立等待计数器
        muduo::CountDownLatch _downlatch;
        // 运行 EventLoop 的 IO 线程
        muduo::net::EventLoopThread _loopthread;
        // IO 线程上的 EventLoop 指针
        muduo::net::EventLoop *_baseloop;
        // muduo 底层 TcpClient 实例
        muduo::net::TcpClient _client;

        // 上层应用注册的连接回调函数
        ConnectionCallback _cb_connection;
        // 上层应用注册的关闭回调函数
        CloseCallback _cb_close;
        // 上层应用注册的消息回调函数
        MessageCallback _cb_message;
    };

    // 客户端工厂类，用于创建 MuduoClient 实例
    class ClientFactory {
      public:
        template <typename... Args> static BaseClient::ptr create(Args &&...args) {
            // 创建 MuduoClient 实例，并向上转型为 BaseClient::ptr
            return std::make_shared<MuduoClient>(std::forward<Args>(args)...);
        }
    };
}