/*
 * 实现项目中用到的一些琐碎功能代码
 * 包括日志宏的定义、JSON的序列化和反序列化、以及UUID的生成。
*/
#pragma once
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>
#include <memory>
#include <random>
#include <sstream>
#include <atomic>
#include <iomanip>
#include <jsoncpp/json/json.h>


namespace rpc {
    // --- 日志等级定义 ---
    #define LDBG 0 // Debug (调试) 等级
    #define LINF 1 // Info (信息) 等级
    #define LERR 2 // Error (错误) 等级

    #define LDEFAULT LDBG // 默认的最低日志打印等级

    // --- 核心日志宏实现 ---
    // level: 日志等级, format: 格式化字符串, ...: 可变参数
    #define LOG(level, format, ...) {\
        if (level >= LDEFAULT){\
            time_t t = time(NULL);\
            struct tm *lt = localtime(&t);\
            char time_tmp[32] = {0};\
            strftime(time_tmp, 31, "%m-%d %T", lt);\
            /* 打印日志信息: [时间][文件名:行号] 消息内容 */ \
            fprintf(stdout, "[%s][%s:%d] " format "\n", time_tmp, __FILE__, __LINE__, ##__VA_ARGS__);\
        }\
    }
    // Debug 快捷宏
    #define DLOG(format, ...) LOG(LDBG, format, ##__VA_ARGS__);
    // Info 快捷宏
    #define ILOG(format, ...) LOG(LINF, format, ##__VA_ARGS__);
    // Error 快捷宏
    #define ELOG(format, ...) LOG(LERR, format, ##__VA_ARGS__);

    // --- JSON 序列化/反序列化工具类 (基于 JsonCpp) ---
    class JSON {
    public:
        // 静态方法：将 Json::Value 对象序列化为 std::string
        static bool serialize(const Json::Value &val,  std::string &body) {
            std::stringstream ss;
            // 1. 实例化 Stream Writer Builder (工厂类)
            Json::StreamWriterBuilder swb;
            // 2. 生产 Stream Writer 派生类对象
            std::unique_ptr<Json::StreamWriter> sw(swb.newStreamWriter());
            // 3. 执行写入操作
            int ret = sw->write(val, &ss);
            if (ret != 0) {
                ELOG("json serialize failed!");
                return false;
            }
            body = ss.str();
            return true;
        }

        // 静态方法：将 std::string 反序列化为 Json::Value 对象
        static bool unserialize(const std::string &body, Json::Value &val) {
            Json::CharReaderBuilder crb; // Char Reader Builder (工厂类)
            std::string errs;           // 错误信息字符串
            std::unique_ptr<Json::CharReader> cr(crb.newCharReader());
            
            // 执行解析操作
            bool ret = cr->parse(body.c_str(), body.c_str() + body.size(), &val, &errs);
            if (ret == false) {
                ELOG("json unserialize failed : %s", errs.c_str());
                return false;
            }
            return true;
        }
    };

    // --- UUID 生成工具类 ---
    class UUID {
    public:
        // 静态方法：生成一个基于时间和随机数的 UUID 字符串
        static std::string uuid() {
            std::stringstream ss;
            // 1. 构造一个机器随机数对象 (作为种子)
            std::random_device rd;
            // 2. 以机器随机数为种子构造伪随机数对象 (MT19937)
            std::mt19937 generator (rd());
            // 3. 构造限定数据范围的对象 (0-255)
            std::uniform_int_distribution<int> distribution(0, 255);
            
            // 4. 生成UUID前半部分 (基于随机数)
            for (int i = 0; i < 8; i++) {
                if (i == 4 || i == 6) ss << "-";
                // 设置宽度2, 填充'0', 转换为16进制
                ss << std::setw(2) << std::setfill('0') <<std::hex << distribution(generator);
            }
            ss << "-";
            
            // 5. 生成UUID后半部分 (基于原子递增序号，确保唯一性)
            static std::atomic<size_t> seq(1);  // 原子序号，线程安全
            size_t cur = seq.fetch_add(1);      // 获取当前值并递增
            
            // 将8字节序号逐字节组织成16进制字符串
            for (int i = 7; i >= 0; i--) {
                if (i == 5) ss << "-";
                // 提取 cur 的第 i 个字节 (从高位开始)
                ss << std::setw(2) << std::setfill('0') << std::hex << ((cur >> (i*8)) & 0xFF);
            }
            return ss.str(); // 返回生成的 UUID
        }
    };
}