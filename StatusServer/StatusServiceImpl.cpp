#include "StatusServiceImpl.h"
#include "ConfigMgr.h"
#include "const.h"
#include "RedisMgr.h"
#include <climits>

std::string generate_unique_string() {
	// 创建UUID对象
	boost::uuids::uuid uuid = boost::uuids::random_generator()();

	// 将UUID转换为字符串
	std::string unique_string = to_string(uuid);

	return unique_string;
}

Status StatusServiceImpl::GetChatServer(ServerContext* context, const GetChatServerReq* request, GetChatServerRsp* reply)
{
	std::string prefix("llfc status server has received :  ");
	const auto& server = getChatServer();
	reply->set_host(server.host);
	reply->set_port(server.port);
	reply->set_error(ErrorCodes::Success);
	reply->set_token(generate_unique_string());
	insertToken(request->uid(), reply->token());
	return Status::OK;
}

StatusServiceImpl::StatusServiceImpl()
{
	auto& cfg = ConfigMgr::Inst();
	std::string server_list = cfg["chatserver"]["Name"];

	std::cout << "chatserver Name = [" << server_list << "]" << std::endl;

	std::vector<std::string> words;
	std::stringstream ss(server_list);
	std::string word;

	while (std::getline(ss, word, ',')) {
		std::cout << "split server section = [" << word << "]" << std::endl;
		words.push_back(word);
	}

	for (auto& word : words) {
		std::cout << "try load section [" << word << "]" << std::endl;
		std::cout << "Name = [" << cfg[word]["Name"] << "]" << std::endl;
		std::cout << "Host = [" << cfg[word]["Host"] << "]" << std::endl;
		std::cout << "Port = [" << cfg[word]["Port"] << "]" << std::endl;

		if (cfg[word]["Name"].empty()) {
			std::cout << "skip section [" << word << "] because Name is empty" << std::endl;
			continue;
		}

		ChatServer server;
		server.port = cfg[word]["Port"];
		server.host = cfg[word]["Host"];
		server.name = cfg[word]["Name"];
		_servers[server.name] = server;

		std::cout << "add chat server: "
			<< server.name << " "
			<< server.host << ":"
			<< server.port << std::endl;
	}

	std::cout << "_servers.size() after init = " << _servers.size() << std::endl;
}


ChatServer StatusServiceImpl::getChatServer() {
	std::lock_guard<std::mutex> guard(_server_mtx);
	// 安全获取第一个元素
	std::cout << "=== getChatServer called, _servers.size() = "
		<< _servers.size() << std::endl;
	std::fflush(stdout); // 确保立即输出
	auto it = _servers.begin();
	auto minServer = it->second;  // 此时 it 有效（因已判空）
	auto count_str = RedisMgr::GetInstance()->HGet(LOGIN_COUNT, minServer.name);
	if (count_str.empty()) {
		//不存在则默认设置为最大
		minServer.con_count = INT_MAX;
	}
	else {
		minServer.con_count = std::stoi(count_str);
	}

	// 使用范围基于for循环
	for ( auto& server : _servers) {
		
		if (server.second.name == minServer.name) {
			continue;
		}

		auto count_str = RedisMgr::GetInstance()->HGet(LOGIN_COUNT, server.second.name);
		if (count_str.empty()) {
			server.second.con_count = INT_MAX;
		}
		else {
			server.second.con_count = std::stoi(count_str);
		}

		if (server.second.con_count < minServer.con_count) {
			minServer = server.second;
		}
	}
	return minServer;
}

Status StatusServiceImpl::Login(ServerContext* context, const LoginReq* request, LoginRsp* reply)
{
	auto uid = request->uid();          // 从请求中提取 uid
	auto token = request->token();      // 从请求中提取 token

	std::string uid_str = std::to_string(uid);
	std::string token_key = USERTOKENPREFIX + uid_str;
	std::string token_value = "";
	bool success = RedisMgr::GetInstance()->Get(token_key, token_value);
	if (!success) {
		reply->set_error(ErrorCodes::UidInvalid);
		return Status::OK;
	}

	if (token_value != token) {
		reply->set_error(ErrorCodes::TokenInvalid);
		return Status::OK;
	}

	reply->set_error(ErrorCodes::Success);  // 登录成功
	reply->set_uid(uid);
	reply->set_token(token);            // 返回原 token（或应返回新 token？）
	return Status::OK;
}

void StatusServiceImpl::insertToken(int uid, std::string token)
{
	std::string uid_str = std::to_string(uid);
	std::string token_key = USERTOKENPREFIX + uid_str;
	RedisMgr::GetInstance()->Set(token_key, token);
}

