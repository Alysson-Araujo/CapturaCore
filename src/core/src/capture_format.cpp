#include "core/capture_format.hpp"
#include <sstream>
#include <iomanip>

namespace captura {

std::string pixelFormatToString(PixelFormat format) {
    switch (format) {
        case PixelFormat::Unknown: return "Unknown";
        case PixelFormat::YUY2: return "YUY2";
        case PixelFormat::NV12: return "NV12";
        case PixelFormat::RGB24: return "RGB24";
        case PixelFormat::RGB32: return "RGB32";
        case PixelFormat::MJPEG: return "MJPEG";
        case PixelFormat::H264: return "H264";
        case PixelFormat::UYVY: return "UYVY";
        case PixelFormat::I420: return "I420";
    }
    return "Unknown";
}

std::string CaptureFormat::toString() const {
    std::ostringstream oss;
    oss << width << "x" << height << " @ ";
    oss << std::fixed << std::setprecision(2) << frameRate << " fps";
    oss << " (" << pixelFormatToString(pixelFormat) << ")";
    return oss.str();
}

uint32_t CaptureFormat::calculateStride(uint32_t width, PixelFormat format) {
    uint32_t bpp = getBytesPerPixel(format);
    uint32_t stride = width * bpp;
    
    // Align to 4-byte boundary (common in video APIs)
    return (stride + 3) & ~3;
}

uint32_t CaptureFormat::calculateSize(uint32_t width, uint32_t height, PixelFormat format) {
    switch (format) {
        case PixelFormat::YUY2:
        case PixelFormat::UYVY:
            return width * height * 2;  // 4:2:2 format
            
        case PixelFormat::NV12:
        case PixelFormat::I420:
            return width * height * 3 / 2;  // 4:2:0 format
            
        case PixelFormat::RGB24:
            return width * height * 3;
            
        case PixelFormat::RGB32:
            return width * height * 4;
            
        case PixelFormat::MJPEG:
        case PixelFormat::H264:
            // Compressed formats don't have fixed size
            return width * height * 3;  // Estimate
            
        default:
            return 0;
    }
}

uint32_t CaptureFormat::getBytesPerPixel(PixelFormat format) {
    switch (format) {
        case PixelFormat::YUY2:
        case PixelFormat::UYVY:
            return 2;  // 2 bytes per pixel in 4:2:2
            
        case PixelFormat::NV12:
        case PixelFormat::I420:
            return 1;  // Y plane is 1 byte per pixel
            
        case PixelFormat::RGB24:
            return 3;
            
        case PixelFormat::RGB32:
            return 4;
            
        default:
            return 0;
    }
}

} // namespace captura
