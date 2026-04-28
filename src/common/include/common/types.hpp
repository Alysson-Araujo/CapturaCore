#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <chrono>

namespace captura {

// Pixel formats
enum class PixelFormat {
    Unknown,
    YUY2,      // YUYV 4:2:2
    NV12,      // Y plane + UV interleaved
    RGB24,     // RGB 8-8-8
    RGB32,     // RGB 8-8-8-8 (RGBA)
    MJPEG,     // Motion JPEG
    H264,      // H.264 compressed
    UYVY,      // UYVY 4:2:2
    I420       // YUV 4:2:0 planar
};

std::string pixelFormatToString(PixelFormat format);
PixelFormat stringToPixelFormat(const std::string& str);

// Device types
enum class DeviceType {
    Unknown,
    Webcam,
    CaptureCard,
    VirtualCamera
};

std::string deviceTypeToString(DeviceType type);

// Device status
enum class DeviceStatus {
    Unknown,
    Available,
    InUse,
    Disconnected,
    Error
};

std::string deviceStatusToString(DeviceStatus status);

// Capture state
enum class CaptureState {
    Idle,
    Starting,
    Running,
    Paused,
    Stopping,
    Error
};

std::string captureStateToString(CaptureState state);

// Viewport modes
enum class ViewportMode {
    Fit,       // Letterbox/pillarbox maintaining aspect ratio
    Fill,      // Fill window, crop if necessary
    Stretch    // Stretch to fill (distorts)
};

// Time point alias
using TimePoint = std::chrono::high_resolution_clock::time_point;

// Helper to get current time
inline TimePoint now() {
    return std::chrono::high_resolution_clock::now();
}

} // namespace captura
