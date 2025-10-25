#include "common/logger.h"
#include <iostream>

namespace kvstore {

Logger& Logger::instance() {
    static Logger instance;
    return instance;
}

Logger::Logger() : min_level_(LogLevel::INFO) {}

Logger::~Logger() {
    if (file_stream_.is_open()) {
        file_stream_.close();
    }
}

void Logger::set_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    min_level_ = level;
}

void Logger::set_log_file(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
        file_stream_.close();
    }
    file_stream_.open(filename, std::ios::app);
}

void Logger::log(LogLevel level, const std::string& message, 
                const char* file, int line) {
    if (level < min_level_) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ostringstream log_line;
    log_line << "[" << get_timestamp() << "] "
             << "[" << level_to_string(level) << "] "
             << "[" << file << ":" << line << "] "
             << message;
    
    std::string final_message = log_line.str();
    
    // Always log to console
    if (level >= LogLevel::ERROR) {
        std::cerr << final_message << std::endl;
    } else {
        std::cout << final_message << std::endl;
    }
    
    // Also log to file if configured
    if (file_stream_.is_open()) {
        file_stream_ << final_message << std::endl;
        file_stream_.flush();
    }
}

std::string Logger::level_to_string(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:   return "DEBUG";
        case LogLevel::INFO:    return "INFO";
        case LogLevel::WARNING: return "WARN";
        case LogLevel::ERROR:   return "ERROR";
        case LogLevel::FATAL:   return "FATAL";
        default:                return "UNKNOWN";
    }
}

std::string Logger::get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

} // namespace kvstore

