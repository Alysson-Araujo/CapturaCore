#pragma once

#include <source_location>
#include <string>
#include <optional>

namespace captura {

enum class ErrorCategory {
    Device,        // Device errors (not found, in use, disconnected)
    Format,        // Format negotiation errors
    Capture,       // Capture session errors
    Render,        // Rendering errors
    System,        // System errors (COM, DirectX, memory)
    Config,        // Configuration errors
    Unknown
};

struct Error {
    ErrorCategory category;
    int code;
    std::string message;
    std::optional<std::string> details;
    std::source_location location;
    
    Error(ErrorCategory cat, int c, std::string msg,
          std::source_location loc = std::source_location::current())
        : category(cat)
        , code(c)
        , message(std::move(msg))
        , location(loc) {}
    
    Error(ErrorCategory cat, int c, std::string msg, std::string det,
          std::source_location loc = std::source_location::current())
        : category(cat)
        , code(c)
        , message(std::move(msg))
        , details(std::move(det))
        , location(loc) {}
    
    std::string toString() const;
    std::string getUserFriendlyMessage() const;
    std::string categoryToString() const;
};

} // namespace captura
