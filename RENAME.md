# RPC Framework

基于 C++ 和 Muduo 网络库开发的高性能 RPC 框架。

## 特性
- 自定义 LV 协议，自动处理 TCP 粘包
- 模板化消息分发，类型安全
- 支持多种消息类型（RPC、主题、服务）
- JSON 序列化，易于调试

## 快速开始
```bash
make
./server_test
./client_test