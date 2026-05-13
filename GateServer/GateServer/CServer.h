#pragma once
#include <string>
#include "const.h"

class CServer :public std::enable_shared_from_this<CServer>
{
public:
	//绑定端口（bind）  开始监听（listen）
	CServer(boost::asio::io_context& ioc, unsigned short& port);
	void Start();
private:
	tcp::acceptor  _acceptor;   //监听端口
	net::io_context& _ioc; //事件循环

};