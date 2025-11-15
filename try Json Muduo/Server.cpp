#include <iostream>
#include <muduo/net/Buffer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/TcpServer.h>
#include <string>
#include <unordered_map>

class DictServer {
public:
  DictServer(int port) : _server(&_baseloop, 
    muduo::net::InetAddress("0.0.0.0", port),
    "DictServer", muduo::net ::TcpServer::kReusePort) 
    {
        _server.setConnectionCallback(std::bind(&DictServer::onConection,this,std::placeholders::_1));
        _server.setMessageCallback(std::bind(&DictServer::onMessage,this,
            std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    }

  void start() {
    _server.start();
    _baseloop.loop();
  }

private:
  DictServer()=delete;

  void onConection(const muduo::net::TcpConnectionPtr &conn) {
    if (conn->connected()) {
      std::cout << "连接建立" << std::endl;
    } else {
      std::cout << "连接断开" << std::endl;
    }
  }

  void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp) {
    static std::unordered_map<std::string, std::string> dict_map = {
        {"hello", "你好"}, 
        {"world", "世界"}, 
        {"Philia093", "桃子"},
        {"Cyrene","昔涟。是桃子。是爱。\n"
        "昔涟是。粉头发。尖耳朵。\n"
        "昔涟是。女孩。祭司。\n"
        "昔涟是。不喜欢眼泪。嘻嘻哈哈。\n"
        "昔涟是。温柔。爱美。会写诗。\n"
        "\n" 
        "昔涟是。长不高的，会说话的。随风逝去的，仍被留下的。\n"
        "昔涟是。每一句最后的，一直咯咯笑的，像是小尾巴的♪\n"
        "昔涟是，哭着诞生的，脆弱的，透明的，像是水晶的。\n"
        "昔涟是，笑着道别的，柔软的，粉色的，像是花的。\n"
        "\n" 
        "昔涟，是桃子，是爱♪"}
    };

    std::string msg = buf->retrieveAllAsString();
    std::string res;

    auto it = dict_map.find(msg);
    if (it != dict_map.end()) {
      res = it->second;
    } else {
      res = "未知单词";
    }

    conn->send(res);
  }

private:
  muduo::net::TcpServer _server;
  muduo::net::EventLoop _baseloop;
};

int main(){
    DictServer server(9090);
    server.start();
    return 0;
}