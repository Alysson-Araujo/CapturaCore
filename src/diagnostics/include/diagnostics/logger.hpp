#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <filesystem>
#include <memory>

namespace captura {

class Logger {
public:
    static Logger& instance();
    
    void init(const std::filesystem::path& logPath,
              spdlog::level::level_enum level = spdlog::level::info);
    
    // Logging methods
    template<typename... Args>
    void info(fmt::format_string<Args...> fmt, Args&&... args) {
        if (logger_) {
            logger_->info(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void warn(fmt::format_string<Args...> fmt, Args&&... args) {
        if (logger_) {
            logger_->warn(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void error(fmt::format_string<Args...> fmt, Args&&... args) {
        if (logger_) {
            logger_->error(fmt, std::forward<Args>(args)...);
        }
    }
    
    template<typename... Args>
    void debug(fmt::format_string<Args...> fmt, Args&&... args) {
        if (logger_) {
            logger_->debug(fmt, std::forward<Args>(args)...);
        }
    }
    
    void setLevel(spdlog::level::level_enum level);
    void flush();
    
private:
    Logger() = default;
    ~Logger() = default;
    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::shared_ptr<spdlog::logger> logger_;
};

} // namespace captura

// Convenience macros
#define LOG_INFO(...) captura::Logger::instance().info(__VA_ARGS__)
#define LOG_WARN(...) captura::Logger::instance().warn(__VA_ARGS__)
#define LOG_ERROR(...) captura::Logger::instance().error(__VA_ARGS__)
#define LOG_DEBUG(...) captura::Logger::instance().debug(__VA_ARGS__)
