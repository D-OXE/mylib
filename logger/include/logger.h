#pragma once

#include <fstream>
#include <mutex>
#include <string>
namespace utils {
	enum LogLevel {
		INFO = 0,
		WARN,
		ERROR
	};


	class Logger
	{
	public:
		Logger(const std::string& filename);
		~Logger();

		int info(const std::string& msg, const char* file = nullptr, int line = 0, const char* func = nullptr);

		int warn(const std::string& msg, const char* file = nullptr, int line = 0, const char* func = nullptr);

		int error(const std::string& msg, const char* file = nullptr, int line = 0, const char* func = nullptr);

		Logger(const Logger&) = delete;
		Logger& operator=(const Logger&) = delete;

	private:
		std::string generate_log_string(LogLevel level, const std::string& message, const char* file, int line, const char* func) const;
		int Log_write_func(const std::string& log_line);	// 外部接口的内部接口, 最好写入之后立即flush
		std::string Level_to_String(LogLevel level) const;				// 日志级别转字符串
		std::string get_CurTimeString() const;							// 获取当前时间字符串

		std::mutex Mtx;
		std::ofstream saved_File;
	};
}