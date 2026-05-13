#include "LogicSystem.h"
#include <csignal>
#include <thread>
#include <mutex>
#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigMgr.h"
using namespace std;
bool bstop = false;
std::condition_variable cond_quit;
std::mutex mutex_quit;

int main()
{
	try {
		auto& cfg = ConfigMgr::Inst();
		auto pool = AsioIOServicePool::GetInstance();
		boost::asio::io_context  io_context;
		boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
		signals.async_wait([&io_context, pool](auto, auto) {
			io_context.stop();
			pool->Stop();
			});
		auto port_str = cfg["SelfServer"]["Port"];
		CServer s(io_context, atoi(port_str.c_str()));
		io_context.run();
	}
	catch (std::exception& e) {
		std::cerr << "Exception: " << e.what() << endl;
	}

}

//int main()
//{
//    try {
//        auto& cfg = ConfigMgr::Inst();
//        auto pool = AsioIOServicePool::GetInstance();
//        boost::asio::io_context io_context;
//
//        boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
//        signals.async_wait([&io_context, pool](auto, auto) {
//            std::cout << "Shutting down server..." << std::endl;
//            io_context.stop();
//            pool->Stop();
//            // LogicSystem::GetInstance()->Stop();  // 暂时注释掉
//            });
//
//        auto port_str = cfg["SelfServer"]["Port"];
//        CServer s(io_context, atoi(port_str.c_str()));
//
//        // 确保 LogicSystem 被初始化
//        LogicSystem::GetInstance();
//
//        std::cout << "Server started successfully. Listening on port: "
//            << port_str << std::endl;
//        std::cout << "Press Ctrl+C to stop..." << std::endl;
//
//        io_context.run();
//
//        std::cout << "Server stopped." << std::endl;
//    }
//    catch (std::exception& e) {
//        std::cerr << "Exception: " << e.what() << endl;
//        return 1;
//    }
//
//    return 0;
//}