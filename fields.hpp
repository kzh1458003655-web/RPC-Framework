#pragma once
#include <string>
#include <unordered_map>

namespace rpc {
    // 消息字段键值定义
    #define KEY_METHOD      "method"        // 方法名
    #define KEY_PARAMS      "parameters"    // 参数
    #define KEY_TOPIC_KEY   "topic_key"     // 主题键
    #define KEY_TOPIC_MSG   "topic_msg"     // 主题消息
    #define KEY_OPTYPE      "optype"        // 操作类型
    #define KEY_HOST        "host"          // 主机
    #define KEY_HOST_IP     "ip"            // IP地址
    #define KEY_HOST_PORT   "port"          // 端口号
    #define KEY_RCODE       "rcode"         // 返回码
    #define KEY_RESULT      "result"        // 结果

    // 消息类型枚举
    enum class MType {
        REQ_RPC = 0,        // RPC请求
        RSP_RPC,            // RPC响应
        REQ_TOPIC,          // 主题请求
        RSP_TOPIC,          // 主题响应
        REQ_SERVICE,        // 服务请求
        RSP_SERVICE         // 服务响应
    };

    // 返回码枚举
    enum class RCode {
        RCODE_OK = 0,                   // 成功处理
        RCODE_PARSE_FAILED,             // 消息解析失败
        RCODE_ERROR_MSGTYPE,            // 消息类型错误
        RCODE_INVALID_MSG,              // 无效消息
        RCODE_DISCONNECTED,             // 连接已断开
        RCODE_INVALID_PARAMS,           // 无效的Rpc参数
        RCODE_NOT_FOUND_SERVICE,        // 没有找到对应的服务
        RCODE_INVALID_OPTYPE,           // 无效的操作类型
        RCODE_NOT_FOUND_TOPIC,          // 没有找到对应的主题
        RCODE_INTERNAL_ERROR            // 内部错误
    };
    
    // 根据返回码获取错误原因描述
    static std::string errReason(RCode code) {
        // 错误码与描述映射表
        static std::unordered_map<RCode, std::string> err_map = {
            {RCode::RCODE_OK, "成功处理！"},
            {RCode::RCODE_PARSE_FAILED, "消息解析失败！"},
            {RCode::RCODE_ERROR_MSGTYPE, "消息类型错误！"},
            {RCode::RCODE_INVALID_MSG, "无效消息"},
            {RCode::RCODE_DISCONNECTED, "连接已断开！"},
            {RCode::RCODE_INVALID_PARAMS, "无效的Rpc参数！"},
            {RCode::RCODE_NOT_FOUND_SERVICE, "没有找到对应的服务！"},
            {RCode::RCODE_INVALID_OPTYPE, "无效的操作类型"},
            {RCode::RCODE_NOT_FOUND_TOPIC, "没有找到对应的主题！"},
            {RCode::RCODE_INTERNAL_ERROR, "内部错误！"}
        };
        auto it = err_map.find(code);
        if (it == err_map.end()) {
            return "未知错误！";
        }
        return it->second;
    }

    // RPC请求类型枚举
    enum class RType {
        REQ_ASYNC = 0,      // 异步请求
        REQ_CALLBACK        // 回调请求
    };

    // 主题操作类型枚举
    enum class TopicOptype {
        TOPIC_CREATE = 0,   // 创建主题
        TOPIC_REMOVE,       // 移除主题
        TOPIC_SUBSCRIBE,    // 订阅主题
        TOPIC_CANCEL,       // 取消订阅
        TOPIC_PUBLISH       // 发布消息
    };

    // 服务操作类型枚举
    enum class ServiceOptype {
        SERVICE_REGISTRY = 0,   // 服务注册
        SERVICE_DISCOVERY,      // 服务发现
        SERVICE_ONLINE,         // 服务上线
        SERVICE_OFFLINE,        // 服务下线
        SERVICE_UNKNOW          // 未知服务操作
    };
}