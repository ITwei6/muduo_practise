
#include <muduo/net/Buffer.h>
#include <muduo/net/TcpServer.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/EventLoop.h>
#include <iostream>
#include <string>
#include <unordered_map>

static std::unordered_map<std::string,std::string> dict={
    {"hello","你好"},
    {"apple","苹果"},
    {"happy","开心"},
    {"option","选择"}
};
class DictServer
{   
    public:
        DictServer(uint32_t port):
        _server(&_baseloop,muduo::net::InetAddress("0.0.0.0",port),
        "Dict",muduo::net::TcpServer::kNoReusePort)
        {
            //设置阶段性回调函数
            _server.setConnectionCallback(std::bind(&DictServer::OnConnected,this,std::placeholders::_1));
            _server.setMessageCallback(std::bind(&DictServer::OnMessage,this,std::placeholders::_1,std::placeholders::_2));
        }
        void Start()
        {
            _server.start();//启动监听;
            _baseloop.loop();//死循环进行事件监控
        }
    private:
        void OnConnected(const muduo::net::TcpConnectionPtr&con)
        {
            if(con->connected())
            {
                std::cout<<"连接建立成功\n";
            }
            else
            {
                std::cout<<"连接建立失败\n";
            }
        }
        void OnMessage(const muduo::net::TcpConnectionPtr&con,muduo::net::Buffer* buf)
        {
            std::string res;
            //去除缓冲区中的数据
            std::string str=buf->retrieveAllAsString();
            //进行翻译
            auto it=dict.find(str);
            if(it==dict.end())
            {
                res="未知英文";
            }
            else
            {
                res=it->second;
            }
            //将响应发送给客户端
            con->send(res);
        }
    private:
       muduo::net::EventLoop _baseloop;
       muduo::net::TcpServer _server; 
        
};


int main()
{
    DictServer svr(9000);
    svr.Start();
}