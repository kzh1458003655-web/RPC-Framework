#pragma once
#include "detail.hpp"
#include "fields.hpp"
#include "abstract.hpp"


namespace rpc {
    // 定义地址类型，包含IP地址字符串和端口号整数
    typedef std::pair<std::string, int> Address;
    
    // JSON消息基类，继承自BaseMessage，提供JSON序列化/反序列化功能
    class JsonMessage : public BaseMessage {
        public:
            using ptr = std::shared_ptr<JsonMessage>;
            // 序列化：将JSON对象转换为字符串
            virtual std::string serialize() override {
                std::string body;
                bool ret = JSON::serialize(_body, body);
                if (ret == false) {
                    return std::string();
                }
                return body;
            }
            // 反序列化：将字符串解析为JSON对象
            virtual bool unserialize(const std::string &msg) override {
                return JSON::unserialize(msg, _body);
            }
        protected:
            Json::Value _body;  // 保护的JSON消息体，供派生类访问
    };

    // JSON请求基类，所有请求类型的父类
    class JsonRequest : public JsonMessage {
        public:
            using ptr = std::shared_ptr<JsonRequest>;
    };
    
    // JSON响应基类，所有响应类型的父类
    class JsonResponse : public JsonMessage {
        public:
            using ptr = std::shared_ptr<JsonResponse>;
            // 检查响应消息格式的有效性
            virtual bool check() override {
                //在响应中，大部分的响应都只有响应状态码
                //因此只需要判断响应状态码字段是否存在，类型是否正确即可
                if (_body[KEY_RCODE].isNull() == true) {
                    ELOG("响应中没有响应状态码！");
                    return false;
                }
                if (_body[KEY_RCODE].isIntegral() == false) {
                    ELOG("响应状态码类型错误！");
                    return false;
                }
                return true;
            }
            // 获取响应状态码
            virtual RCode rcode() {
                return (RCode)_body[KEY_RCODE].asInt();
            }
            // 设置响应状态码
            virtual void setRCode(RCode rcode) {
                _body[KEY_RCODE] = (int)rcode;
            }
    };

    // RPC请求类，用于远程过程调用请求
    class RpcRequest : public JsonRequest {
        public:
            using ptr = std::shared_ptr<RpcRequest>;
            // 检查RPC请求格式的有效性
            virtual bool check() override {
                //rpc请求中，包含请求方法名称-字符串，参数字段-对象
                if (_body[KEY_METHOD].isNull() == true ||
                    _body[KEY_METHOD].isString() == false) {
                    ELOG("RPC请求中没有方法名称或方法名称类型错误！");
                    return false;
                }
                if (_body[KEY_PARAMS].isNull() == true ||
                    _body[KEY_PARAMS].isObject() == false) {
                    ELOG("RPC请求中没有参数信息或参数信息类型错误！");
                    return false;
                }
                return true;
            }
            // 获取方法名称
            std::string method() {
                return _body[KEY_METHOD].asString();
            }
            // 设置方法名称
            void setMethod(const std::string &method_name) {
                _body[KEY_METHOD] = method_name;
            }
            // 获取参数对象
            Json::Value params() {
                return _body[KEY_PARAMS];
            }
            // 设置参数对象
            void setParams(const Json::Value &params) {
                _body[KEY_PARAMS] = params;
            }
    };
    
    // 主题请求类，用于主题相关的操作请求
    class TopicRequest : public JsonRequest {
        public:
            using ptr = std::shared_ptr<TopicRequest>;
            // 检查主题请求格式的有效性
            virtual bool check() override {
                //rpc请求中，包含请求方法名称-字符串，参数字段-对象
                if (_body[KEY_TOPIC_KEY].isNull() == true ||
                    _body[KEY_TOPIC_KEY].isString() == false) {
                    ELOG("主题请求中没有主题名称或主题名称类型错误！");
                    return false;
                }
                if (_body[KEY_OPTYPE].isNull() == true ||
                    _body[KEY_OPTYPE].isIntegral() == false) {
                    ELOG("主题请求中没有操作类型或操作类型的类型错误！");
                    return false;
                }
                // 如果是发布操作，必须包含消息内容字段
                if (_body[KEY_OPTYPE].asInt() == (int)TopicOptype::TOPIC_PUBLISH &&
                    (_body[KEY_TOPIC_MSG].isNull() == true ||
                    _body[KEY_TOPIC_MSG].isString() == false)) {
                    ELOG("主题消息发布请求中没有消息内容字段或消息内容类型错误！");
                    return false;
                }
                return true;
            }
            
            // 获取主题键
            std::string topicKey() {
                return _body[KEY_TOPIC_KEY].asString();
            }
            // 设置主题键
            void setTopicKey(const std::string &key) {
                _body[KEY_TOPIC_KEY] = key;
            }
            // 获取操作类型
            TopicOptype optype() {
                return (TopicOptype)_body[KEY_OPTYPE].asInt();
            }
            // 设置操作类型
            void setOptype(TopicOptype optype) {
                _body[KEY_OPTYPE] = (int)optype;
            }
            // 获取主题消息内容
            std::string topicMsg() {
                return _body[KEY_TOPIC_MSG].asString();
            }
            // 设置主题消息内容
            void setTopicMsg(const std::string &msg) {
                _body[KEY_TOPIC_MSG] = msg;
            }

    };
    
    // 服务请求类，用于服务注册、发现等操作
    class ServiceRequest : public JsonRequest {
        public:
            using ptr = std::shared_ptr<ServiceRequest>;
            // 检查服务请求格式的有效性
            virtual bool check() override {
                //rpc请求中，包含请求方法名称-字符串，参数字段-对象
                if (_body[KEY_METHOD].isNull() == true ||
                    _body[KEY_METHOD].isString() == false) {
                    ELOG("服务请求中没有方法名称或方法名称类型错误！");
                    return false;
                }
                if (_body[KEY_OPTYPE].isNull() == true ||
                    _body[KEY_OPTYPE].isIntegral() == false) {
                    ELOG("服务请求中没有操作类型或操作类型的类型错误！");
                    return false;
                }
                // 非服务发现操作必须包含有效的主机地址信息
                if (_body[KEY_OPTYPE].asInt() != (int)(ServiceOptype::SERVICE_DISCOVERY) &&
                    (_body[KEY_HOST].isNull() == true ||
                    _body[KEY_HOST].isObject() == false ||
                    _body[KEY_HOST][KEY_HOST_IP].isNull() == true ||
                    _body[KEY_HOST][KEY_HOST_IP].isString() == false ||
                    _body[KEY_HOST][KEY_HOST_PORT].isNull() == true ||
                    _body[KEY_HOST][KEY_HOST_PORT].isIntegral() == false)) {
                    ELOG("服务请求中主机地址信息错误！");
                    return false;
                }
                return true;
            }
            
            // 获取服务方法名称
            std::string method() {
                return _body[KEY_METHOD].asString();
            }
            // 设置服务方法名称
            void setMethod(const std::string &name) {
                _body[KEY_METHOD] = name;
            }
            // 获取服务操作类型
            ServiceOptype optype() {
                return (ServiceOptype)_body[KEY_OPTYPE].asInt();
            }
            // 设置服务操作类型
            void setOptype(ServiceOptype optype) {
                _body[KEY_OPTYPE] = (int)optype;
            }
            // 获取主机地址
            Address host() {
                Address addr;
                addr.first = _body[KEY_HOST][KEY_HOST_IP].asString();
                addr.second = _body[KEY_HOST][KEY_HOST_PORT].asInt();
                return addr;
            }
            // 设置主机地址
            void setHost(const Address &host) {
                Json::Value val;
                val[KEY_HOST_IP] = host.first;
                val[KEY_HOST_PORT] = host.second;
                _body[KEY_HOST] = val;
            }
    };
    
    // RPC响应类，用于远程过程调用响应
    class RpcResponse : public JsonResponse {
        public:
            using ptr = std::shared_ptr<RpcResponse>;
            // 检查RPC响应格式的有效性
            virtual bool check() override {
                if (_body[KEY_RCODE].isNull() == true ||
                    _body[KEY_RCODE].isIntegral() == false) {
                    ELOG("响应中没有响应状态码,或状态码类型错误！");
                    return false;
                }
                if (_body[KEY_RESULT].isNull() == true) {
                    ELOG("响应中没有Rpc调用结果,或结果类型错误！");
                    return false;
                }
                return true;
            }
            // 获取RPC调用结果
            Json::Value result() {
                return _body[KEY_RESULT];
            }
            // 设置RPC调用结果
            void setResult(const Json::Value &result) {
                _body[KEY_RESULT] = result;
            }
    };
    
    // 主题响应类，用于主题操作的响应
    class TopicResponse : public JsonResponse {
        public:
            using ptr = std::shared_ptr<TopicResponse>;
    };
    
    // 服务响应类，用于服务操作的响应
    class ServiceResponse : public JsonResponse {
        public:
            using ptr = std::shared_ptr<ServiceResponse>;
            // 检查服务响应格式的有效性
            virtual bool check() override {
                if (_body[KEY_RCODE].isNull() == true ||
                    _body[KEY_RCODE].isIntegral() == false) {
                    ELOG("响应中没有响应状态码,或状态码类型错误！");
                    return false;
                }
                if (_body[KEY_OPTYPE].isNull() == true ||
                    _body[KEY_OPTYPE].isIntegral() == false) {
                    ELOG("响应中没有操作类型,或操作类型的类型错误！");
                    return false;
                }
                // 服务发现响应必须包含方法名称和主机地址列表
                if (_body[KEY_OPTYPE].asInt() == (int)(ServiceOptype::SERVICE_DISCOVERY) &&
                   (_body[KEY_METHOD].isNull() == true ||
                    _body[KEY_METHOD].isString() == false ||
                    _body[KEY_HOST].isNull() == true ||
                    _body[KEY_HOST].isArray() == false)) {
                    ELOG("服务发现响应中响应信息字段错误！");
                    return false;
                }
                return true;
            }
            // 获取服务操作类型
            ServiceOptype optype() {
                return (ServiceOptype)_body[KEY_OPTYPE].asInt();
            }
            // 设置服务操作类型
            void setOptype(ServiceOptype optype) {
                _body[KEY_OPTYPE] = (int)optype;
            }
            // 获取服务方法名称
            std::string method() {
                return _body[KEY_METHOD].asString();
            }
            // 设置服务方法名称
            void setMethod(const std::string &method) {
                _body[KEY_METHOD] = method;
            }
            // 设置主机地址列表（用于服务发现响应）
            void setHost(std::vector<Address> addrs) {
                for (auto &addr : addrs) {
                    Json::Value val;
                    val[KEY_HOST_IP] = addr.first;
                    val[KEY_HOST_PORT] = addr.second;
                    _body[KEY_HOST].append(val);
                }
            }
            // 获取主机地址列表
            std::vector<Address> hosts() {
                std::vector<Address> addrs;
                int sz = _body[KEY_HOST].size();
                for (int i = 0; i < sz; i++) {
                    Address addr;
                    addr.first = _body[KEY_HOST][i][KEY_HOST_IP].asString();
                    addr.second = _body[KEY_HOST][i][KEY_HOST_PORT].asInt();
                    addrs.push_back(addr);
                }
                return addrs;
            }
    };

    // 消息工厂类，用于创建各种类型的消息对象
    class MessageFactory {
        public:
            // 根据消息类型枚举创建对应的消息对象
            static BaseMessage::ptr create(MType mtype) {
                switch(mtype) {
                    case MType::REQ_RPC : return std::make_shared<RpcRequest>();
                    case MType::RSP_RPC : return std::make_shared<RpcResponse>();
                    case MType::REQ_TOPIC : return std::make_shared<TopicRequest>();
                    case MType::RSP_TOPIC : return std::make_shared<TopicResponse>();
                    case MType::REQ_SERVICE : return std::make_shared<ServiceRequest>();
                    case MType::RSP_SERVICE : return std::make_shared<ServiceResponse>();
                }
                return BaseMessage::ptr();  // 默认返回空指针
            }
            
            // 模板方法：使用参数创建指定类型的消息对象
            template<typename T, typename ...Args>
            static std::shared_ptr<T> create(Args&& ...args) {
                return std::make_shared<T>(std::forward(args)...);
            }
    };
}