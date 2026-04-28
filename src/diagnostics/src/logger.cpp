#include "diagnostics/logger.hpp"
#include <iostream>

namespace captura {

Logger& Logger::instance() {
    static Logger instance;
    return instance;
}

void Logger::init(const std::filesystem::path& logPath,
                  spdlog::level::level_enum level) {
    try {
        // Create logs directory if it doesn't exist
        if (!logPath.parent_path().empty()) {
            std::filesystem::create_directories(logPath.parent_path());
        }
        
        // Create sinks
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_level(spdlog::level::debug);
        console_sink->set_pattern("[%H:%M:%S.%e] [%^%l%$] %v");
        
        auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            logPath.string(),
            1024 * 1024 * 10,  // 10 MB
            5                   // 5 rotating files
        );
        file_sink->set_level(spdlog::level::trace);
        file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%s:%#] %v");
        
        // Create logger with both sinks
        std::vector<spdlog::sink_ptr> sinks{console_sink, file_sink};
        logger_ = std::make_shared<spdlog::logger>("captura_core", sinks.begin(), sinks.end());
        logger_->set_level(level);
        logger_->flush_on(spdlog::level::err);
        
        spdlog::register_logger(logger_);
        
        logger_->info("=== CapturaCore Logger Initialized ===");
        
    } catch (const spdlog::spdlog_ex& ex) {
        std::cerr << "Log initialization failed: " << ex.what() << std::endl;
    }
}

void Logger::setLevel(spdlog::level::level_enum level) {
    if (logger_) {
        logger_->set_level(level);
    }
}

void Logger::flush() {
    if (logger_) {
        logger_->flush();
    }
}

} // namespace captura
