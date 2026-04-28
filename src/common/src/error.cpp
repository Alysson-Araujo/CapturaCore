#include "common/error.hpp"
#include "common/types.hpp"
#include <sstream>
#include <format>

namespace captura {

std::string Error::categoryToString() const {
    switch (category) {
        case ErrorCategory::Device: return "Device";
        case ErrorCategory::Format: return "Format";
        case ErrorCategory::Capture: return "Capture";
        case ErrorCategory::Render: return "Render";
        case ErrorCategory::System: return "System";
        case ErrorCategory::Config: return "Config";
        case ErrorCategory::Unknown: return "Unknown";
    }
    return "Unknown";
}

std::string Error::toString() const {
    std::ostringstream oss;
    oss << "[" << categoryToString() << "] ";
    oss << message;
    if (code != 0) {
        oss << " (Code: " << code << ")";
    }
    if (details.has_value()) {
        oss << "\nDetails: " << details.value();
    }
    oss << "\nLocation: " << location.file_name() << ":" << location.line();
    return oss.str();
}

std::string Error::getUserFriendlyMessage() const {
    // Return user-friendly messages based on category and code
    switch (category) {
        case ErrorCategory::Device:
            if (message.find("not found") != std::string::npos) {
                return "Dispositivo não encontrado. Verifique a conexão.";
            }
            if (message.find("in use") != std::string::npos) {
                return "Dispositivo em uso por outro aplicativo. Feche outros programas e tente novamente.";
            }
            if (message.find("disconnected") != std::string::npos) {
                return "Dispositivo foi desconectado durante a captura.";
            }
            return "Erro no dispositivo: " + message;
            
        case ErrorCategory::Format:
            return "Formato de vídeo não suportado. Tente outro formato.";
            
        case ErrorCategory::Capture:
            return "Falha ao iniciar captura. Verifique se o dispositivo está disponível.";
            
        case ErrorCategory::Render:
            return "Erro de renderização. Verifique os drivers gráficos.";
            
        case ErrorCategory::System:
            return "Erro do sistema: " + message;
            
        case ErrorCategory::Config:
            return "Erro de configuração: " + message;
            
        default:
            return message;
    }
}

// TODO: Move these functions to the appropriate modules under src/core/
// They create a circular dependency between common and core
// NOTE: pixelFormatToString and stringToPixelFormat moved to src/core/src/capture_format.cpp

std::string deviceTypeToString(DeviceType type) {
    switch (type) {
        case DeviceType::Unknown: return "Unknown";
        case DeviceType::Webcam: return "Webcam";
        case DeviceType::CaptureCard: return "Capture Card";
        case DeviceType::VirtualCamera: return "Virtual Camera";
    }
    return "Unknown";
}

std::string deviceStatusToString(DeviceStatus status) {
    switch (status) {
        case DeviceStatus::Unknown: return "Unknown";
        case DeviceStatus::Available: return "Available";
        case DeviceStatus::InUse: return "In Use";
        case DeviceStatus::Disconnected: return "Disconnected";
        case DeviceStatus::Error: return "Error";
    }
    return "Unknown";
}

std::string captureStateToString(CaptureState state) {
    switch (state) {
        case CaptureState::Idle: return "Idle";
        case CaptureState::Starting: return "Starting";
        case CaptureState::Running: return "Running";
        case CaptureState::Paused: return "Paused";
        case CaptureState::Stopping: return "Stopping";
        case CaptureState::Error: return "Error";
    }
    return "Unknown";
}

} // namespace captura
