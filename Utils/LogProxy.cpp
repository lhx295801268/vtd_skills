#include "LogProxy.h"
#ifdef ZMQ
#include <mutex>
bool EvalLog::m_connected = false;
zmq::context_t EvalLog::m_ctx;
zmq::socket_t EvalLog::m_sock;
std::string EvalLog::m_address = "";
#endif

//public:

//LogProxy(const LogProxy&) = delete;
//LogProxy& operator=(const LogProxy&) = delete;
//LogProxy(token) :
//	m_ctx(zmq::context_t()),
//	m_sock(zmq::socket_t(m_ctx, zmq::socket_type::pub)) { };
//~LogProxy() { };

extern bool EvalLog::DEBUG_LOG = false;

void EvalLog::Connect(std::string address) {
#ifdef ZMQ
	try
	{
		m_ctx = zmq::context_t(zmq::context_t());
		m_sock = zmq::socket_t(m_ctx, zmq::socket_type::pub);

		m_address = address;
		m_sock.connect(m_address);
		m_connected = m_sock.handle() != nullptr;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
	catch (const std::exception&)
	{
		m_connected = false;
	}
#endif
}
void EvalLog::Close() {
#ifdef ZMQ
	try
	{
		if (m_connected == false) return;
		m_sock.disconnect(m_address);
		m_sock.close();
		m_ctx.close();
		m_connected = false;
	}
	catch (const std::exception&)
	{

	}
#endif
}
void EvalLog::Send(std::string msg) {
#ifdef ZMQ
	if (!m_connected) return;
	m_sock.send(zmq::str_buffer("AlgorithmEval"), zmq::send_flags::sndmore);
	m_sock.send(zmq::buffer(msg), zmq::send_flags::dontwait);
#endif
	//std::remove(msg.begin(), msg.end(), '\n');
	//fmt1::print("@@{}#{}#{}!!\n", LogSymbol, preType, msg);
}

//template <typename... Args>
//void EvalLog::Error(Args &&...args)
//{
//	Write(LogLevel::Error, std::forward<Args>(args)...);
//}
//
//template <typename... Args>
//void EvalLog::Error_stop(Args &&...args)
//{
//	Write(LogLevel::Error, std::forward<Args>(args)...);
//	std::exit(-1);
//}
//
//template <typename... Args>
//void EvalLog::Warn(Args &&...args)
//{
//	Write(LogLevel::Warning, std::forward<Args>(args)...);
//}
//
//template <typename... Args>
//void EvalLog::Info(Args &&...args)
//{
//	Write(LogLevel::Info, std::forward<Args>(args)...);
//}
//
//template <typename... Args>
//void EvalLog::Debug(Args &&...args)
//{
//#ifdef _DEBUG
//	Write(LogLevel::Debug, std::forward<Args>(args)...);
//#endif // 0
//}
////private:
//template <typename... Args>
//void EvalLog::Write(LogLevel level, Args &&...args)
//{
//	std::ostringstream oss;
//	auto tt = Logger_clock::to_time_t(Logger_clock::now());
//	auto time_tm = localtime(&tt);
//	oss << '[';
//	oss << std::setw(2) << std::setfill('0') << time_tm->tm_hour << ':';
//	oss << std::setw(2) << std::setfill('0') << time_tm->tm_min << ':';
//	oss << std::setw(2) << std::setfill('0') << time_tm->tm_sec << "] ";
//	(oss << ... << args);
//
//	std::string msg = oss.str();
//	std::cout << msg << '\n';
//	std::cout.flush();
//	Send(level, msg);
//}
void EvalLog::Dispose() {
	Close();
}