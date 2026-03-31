#pragma once
#include <string>
//#define ZMQ
#ifdef ZMQ
#include "3rd/zmq-4.3.4/zmq.hpp"
//INTERFACE_COMPILE_DEFINITIONS ZMQ_STATIC
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"rpcrt4.lib")
#pragma comment(lib,"iphlpapi.lib")
#endif // ZMQ

//#include "Utils/Singleton.h"
#include "fmt1.h"
#include <iostream>
#include <chrono>
#include <iomanip>

namespace EvalLog
{
	extern bool DEBUG_LOG;

	enum class LogLevel
	{
		Error = 0,
		Warning = 1,
		Info = 2,
		Debug = 3
	};
	//class LogProxy : public Singleton<LogProxy>
	//{
	//public:
	//	LogProxy(const LogProxy&) = delete;
	//	LogProxy& operator=(const LogProxy&) = delete;
	//	LogProxy(token) {};
	//	~LogProxy() {
	//		Dispose();
	//	};
	//private:
#ifdef ZMQ
	extern bool m_connected;
	extern zmq::context_t m_ctx;
	extern zmq::socket_t m_sock;
	extern std::string m_address;
#endif
	using Logger_clock = std::chrono::system_clock;

	void Connect(std::string address);
	void Dispose();
	void Close();
	void Send(std::string msg);

	
	template<typename T>
	void mergeStringsHelper(std::ostringstream& oss, const T& arg) {
		oss << arg;
	}

	template<typename T, typename... Args>
	void mergeStringsHelper(std::ostringstream& oss, const T& arg, const Args&... args) {
		oss << arg;
		mergeStringsHelper(oss, args...);
	}

	template<typename T>
	void mergeStrings2(std::string& str, const T& arg) {
		str += arg;
	}

	template<typename T, typename... Args>
	void mergeStrings2(std::string& str, const T& arg, const Args&... args) {
		str += arg;
		mergeStrings2(str, args...);
	}

	//private:
	template <typename... Args>
	void Write(LogLevel level, Args &&...args)
	{
		//std::ostringstream oss;
		auto tt = Logger_clock::to_time_t(Logger_clock::now());
		auto time_tm = localtime(&tt);
		//oss << '[';
		//oss << std::setw(2) << std::setfill('0') << time_tm->tm_hour << ':';
		//oss << std::setw(2) << std::setfill('0') << time_tm->tm_min << ':';
		//oss << std::setw(2) << std::setfill('0') << time_tm->tm_sec << "] ";

		std::string preType;
		switch (level)
		{
		case LogLevel::Error: preType = "ERROR"; break;
		case LogLevel::Info: preType = "INFO"; break;
		case LogLevel::Warning: preType = "WARNING"; break;
		case LogLevel::Debug: preType = "DEBUG"; break;
		}

		// 定义时间格式
		char buffer[80];
		//std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
		std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", time_tm);
		//oss << '[' << buffer << "] " 
		//	<< '[' << preType << "] ";
		//(oss << ... << args);	//c++14以上支持
		//mergeStringsHelper(oss, args...);	//c++11

		//std::string msg = oss.str();
		std::string msg = "[" + std::string(buffer) + "] " + "[" + preType + "] ";
		mergeStrings2(msg, args...);	//centos编译临时变动

		std::cout << msg << '\n';
		std::cout.flush();
		Send(msg);
	}

	template <typename... Args>
	void Error(Args &&...args)
	{
		Write(LogLevel::Error, std::forward<Args>(args)...);
	}

	template <typename... Args>
	void Error_stop(Args &&...args)
	{
		Write(LogLevel::Error, std::forward<Args>(args)...);
		std::exit(-1);
	}

	template <typename... Args>
	void Warn(Args &&...args)
	{
		Write(LogLevel::Warning, std::forward<Args>(args)...);
	}

	template <typename... Args>
	void Info(Args &&...args)
	{
		Write(LogLevel::Info, std::forward<Args>(args)...);
	}

	template <typename... Args>
	void Debug(Args &&...args)
	{
		if (DEBUG_LOG) {
			Write(LogLevel::Debug, std::forward<Args>(args)...);
		}
	}
}

