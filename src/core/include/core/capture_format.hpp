#pragma once

#include "common/types.hpp"
#include <cstdint>
#include <string>

namespace captura {

struct CaptureFormat {
    uint32_t width;
    uint32_t height;
    double frameRate;               // e.g., 29.97, 60.00
    PixelFormat pixelFormat;
    uint32_t stride;                // Bytes per row
    uint32_t sizeBytes;             // Total frame size in bytes
    
    // Constructors
    CaptureFormat()
        : width(0)
        , height(0)
        , frameRate(0.0)
        , pixelFormat(PixelFormat::Unknown)
        , stride(0)
        , sizeBytes(0) {}
    
    CaptureFormat(uint32_t w, uint32_t h, double fps, PixelFormat fmt)
        : width(w)
        , height(h)
        , frameRate(fps)
        , pixelFormat(fmt)
        , stride(calculateStride(w, fmt))
        , sizeBytes(calculateSize(w, h, fmt)) {}
    
    // Comparison
    bool operator==(const CaptureFormat& other) const {
        return width == other.width &&
               height == other.height &&
               std::abs(frameRate - other.frameRate) < 0.01 &&
               pixelFormat == other.pixelFormat;
    }
    
    bool operator!=(const CaptureFormat& other) const {
        return !(*this == other);
    }
    
    // String representation
    std::string toString() const;
    
    // Helpers
    static uint32_t calculateStride(uint32_t width, PixelFormat format);
    static uint32_t calculateSize(uint32_t width, uint32_t height, PixelFormat format);
    static uint32_t getBytesPerPixel(PixelFormat format);
};

} // namespace captura
