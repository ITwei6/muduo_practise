#include <muduo/net/Buffer.h>
#include <muduo/net/TcpClient.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/EventLoopThread.h>
#include <muduo/base/CountDownLatch.h>
#include <iostream>
#include <string>

class DictClient
{
public:
    DictClient(const std::string ip, uint32_t port) : _down_latch(1),
                                                      _baseloop(_loopthread.startLoop()),
                                                      _client(_baseloop, muduo::net::InetAddress(ip, port), "DictClient")
    {
        // 设置阶段性回调函数
        _client.setConnectionCallback(std::bind(&DictClient::OnConnected, this, std::placeholders::_1));
        _client.setMessageCallback(std::bind(&DictClient::OnMessage, this, std::placeholders::_1, std::placeholders::_2));
        _client.connect(); // 要注意客户端的connect是非阻塞的当实例化后，就会直接往后执行send发送数据，但存在
        // 连接并没有建立成功而访问连接，则会失败，所以要让连接建立成功之前，connect操作处于阻塞状态。
        _down_latch.wait();
    }
    //
    void send(const std::string &str)
    {
        // 不能直接通过服务器发送，而是需要通过客户端的连接才能发送，因为客户端的连接中封装了send
        _con->send(str);
    }

private:
    void OnConnected(const muduo::net::TcpConnectionPtr &con)
    {
        if (con->connected())
        {
            std::cout << "连接建立成功\n";
            _con = con;
            _down_latch.countDown();
        }
        else
        {
            std::cout << "连接建立失败\n";
            _con.reset();
        }
    }
    void OnMessage(const muduo::net::TcpConnectionPtr &con, muduo::net::Buffer *buf)
    {
        // 获取缓冲区中的数据，响应
        std::string str = buf->retrieveAllAsString();
        std::cout << str << std::endl;
    }

private:
    muduo::CountDownLatch _down_latch; // 大于0就阻塞，直到为0就唤
    muduo::net::EventLoopThread _loopthread;
    muduo::net::EventLoop *_baseloop; // 不能在客户端进行loop，会进行死循环，就不能send发送数据了，所以需要在一个线程中执行该eventloop
    // 有一个eventloopthread，里就有一个eventloop进行事件监控，可以让这个线程中的eventloop也监控客户端，线程一实例化就进行监控了。
    muduo::net::TcpClient _client;
    muduo::net::TcpConnectionPtr _con; // 客户端对应的连接
};

int main()
{
    DictClient _client("127.0.0.1",9000);
    while(1)
    {
        std::string str;
        std::cin>>str;
        _client.send(str);
    }
}