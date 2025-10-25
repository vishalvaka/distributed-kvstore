#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>

namespace kvstore {

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    FATAL
};

class Logger {
public:
    static Logger& instance();
    
    void set_level(LogLevel level);
    void set_log_file(const std::string& filename);
    
    void log(LogLevel level, const std::string& message, 
             const char* file, int line);
    
    template<typename... Args>
    void debug(const char* file, int line, Args&&... args) {
        log_formatted(LogLevel::DEBUG, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void info(const char* file, int line, Args&&... args) {
        log_formatted(LogLevel::INFO, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void warning(const char* file, int line, Args&&... args) {
        log_formatted(LogLevel::WARNING, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void error(const char* file, int line, Args&&... args) {
        log_formatted(LogLevel::ERROR, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void fatal(const char* file, int line, Args&&... args) {
        log_formatted(LogLevel::FATAL, file, line, std::forward<Args>(args)...);
    }

private:
    Logger();
    ~Logger();
    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    template<typename... Args>
    void log_formatted(LogLevel level, const char* file, int line, Args&&... args) {
        std::ostringstream oss;
        (oss << ... << args);
        log(level, oss.str(), file, line);
    }
    
    std::string level_to_string(LogLevel level);
    std::string get_timestamp();
    
    LogLevel min_level_;
    std::ofstream file_stream_;
    std::mutex mutex_;
};

// Convenient macros
#define LOG_DEBUG(...) kvstore::Logger::instance().debug(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...) kvstore::Logger::instance().info(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARNING(...) kvstore::Logger::instance().warning(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...) kvstore::Logger::instance().error(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...) kvstore::Logger::instance().fatal(__FILE__, __LINE__, __VA_ARGS__)

} // namespace kvstore

