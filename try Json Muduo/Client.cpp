#include <iostream>
#include <muduo/net/Buffer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpClient.h>  
#include <muduo/net/TcpServer.h>
#include <muduo/base/CountDownLatch.h>
#include <string>
#include <unordered_map>
#include <muduo/net/EventLoopThread.h>

class DictClient{
public:
  DictClient(const std::string &sip, int port) : 
    _baseloop(_loopthread.startLoop()),
    _downlatch(1),
    _client(_baseloop, muduo::net::InetAddress(sip, port), "DictClient")  
  {
    _client.setConnectionCallback(std::bind(&DictClient::onConnection, this, std::placeholders::_1));
    _client.setMessageCallback(
        std::bind(&DictClient::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    _client.connect();
    _downlatch.wait();
  }

  bool send(const std::string &msg){
    if(_conn && _conn->connected()){
      _conn->send(msg);
      return true;
    } else {
      std::cout<<"连接已断开,发送数据失败"<<std::endl;
      return false;
    }
  }

private: 
  void onConnection(const muduo::net::TcpConnectionPtr &conn) {
    if (conn->connected()) {
      std::cout << "连接建立" << std::endl;
      _downlatch.countDown();
      _conn = conn;
    } else {
      std::cout << "连接断开" << std::endl;
      _conn.reset();
    }
  }

  void onMessage(const muduo::net::TcpConnectionPtr &conn, muduo::net::Buffer *buf, muduo::Timestamp) {
    std::string res = buf->retrieveAllAsString();
    std::cout << res << std::endl;
    std::cout.flush();
  }

private:
   muduo::net::EventLoopThread _loopthread;  
  muduo::net::EventLoop *_baseloop;         
  muduo::net::TcpClient _client;            
  muduo::net::TcpConnectionPtr _conn;
  muduo::CountDownLatch _downlatch;
};

int main(){
    DictClient client("127.0.0.1", 9090);
    while(true){
        std::string msg;
        std::getline(std::cin, msg);
        client.send(msg);
    }
    return 0;
}