#include "../include/logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>

using namespace utils;

Logger::Logger(const std::string& filename):saved_File(filename,std::ios::app) {
	if(!this->saved_File.is_open()){
		// 文件已经打开, 出现异常
		std::cerr << "this file: " << filename << " has opened, program exit with exception...\n";
		exit(1);
	}
}

Logger::~Logger() {
	if(saved_File.is_open()){
		this->saved_File.flush();
		this->saved_File.close();
	}
}

std::string Logger::get_CurTimeString() const{
	auto now = std::chrono::system_clock::now();
	auto time_t = std::chrono::system_clock::to_time_t(now);
	std::ostringstream oss;
	oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
	return oss.str();
}

std::string Logger::Level_to_String(LogLevel level) const {
	switch (level) {
	case LogLevel::INFO:  return "Info ";
	case LogLevel::WARN:  return "Warn ";
	case LogLevel::ERROR: return "Error";
	default:              return "Other";
	}
}


// 生成日志字符串的内部接口
std::string Logger::generate_log_string(LogLevel level,const std::string& message,const char* file,int line,const char* func) const {
	auto now = std::chrono::system_clock::now();
	auto time_t = std::chrono::system_clock::to_time_t(now);
	std::ostringstream oss;
	oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");

	std::string level_str;
	switch (level) {
	case LogLevel::INFO:  level_str = "Info "; break;
	case LogLevel::WARN:  level_str = "Warn "; break;
	case LogLevel::ERROR: level_str = "Error"; break;
	default:              level_str = "Other"; break;
	}

	std::ostringstream log_oss;
	log_oss << "[" << oss.str() << "] [" << level_str << "] ";

	// 👇 关键：只有当 file 不为 nullptr 时，才追加位置信息
	if (file != nullptr) {
		log_oss << "(" << file << ":" << line << ") ";
		if (func != nullptr) {
			log_oss << "[" << func << "] ";
		}
	}

	log_oss << message;
	return log_oss.str();
}


// 写入日志文件的内部接口, 加锁保护
int Logger::Log_write_func(const std::string& log_line) {
	std::lock_guard<std::mutex> lock(Mtx);
	saved_File << log_line << "\n";
	saved_File.flush();
	return saved_File.fail() ? -1 : 0;
}


/*
* 生成日志字符串并写入日志文件, 可以选择是否传参 __FILE__, __LINE__, __func__.
* 
*/

//////////////////////////////////////////////////////////////////////////////////////////////////////
int Logger::info(const std::string& msg, const char* file, int line, const char* func) {
	std::string log_str = generate_log_string(LogLevel::INFO, msg, file, line, func);
	return Log_write_func(log_str);
}

int Logger::warn(const std::string& msg, const char* file, int line, const char* func) {
	std::string log_str = generate_log_string(LogLevel::WARN, msg, file, line, func);
	return Log_write_func(log_str);
}

int Logger::error(const std::string& msg, const char* file, int line, const char* func) {
	std::string log_str = generate_log_string(LogLevel::ERROR, msg, file, line, func);
	return Log_write_func(log_str);
}
//////////////////////////////////////////////////////////////////////////////////////////////////////
