#pragma once

#include <cstdint>
#include <vector>
#include <memory>
#include <chrono>

namespace capture {

/**
 * @brief Represents a captured video frame
 */
struct Frame {
    std::vector<uint8_t> data;           // Frame data (raw bytes)
    uint32_t width{0};                   // Width in pixels
    uint32_t height{0};                  // Height in pixels
    uint32_t stride{0};                  // Bytes per row (may include padding)
    uint32_t pixel_format{0};            // Pixel format (FourCC code)
    std::chrono::steady_clock::time_point timestamp; // Capture timestamp
    uint64_t frame_number{0};            // Sequential frame number

    Frame() = default;
    
    Frame(uint32_t w, uint32_t h, uint32_t s, uint32_t format)
        : width(w)
        , height(h)
        , stride(s)
        , pixel_format(format)
        , timestamp(std::chrono::steady_clock::now())
        , frame_number(0)
    {
        data.resize(static_cast<size_t>(stride) * height);
    }

    // Total data size in bytes
    [[nodiscard]] size_t size() const {
        return data.size();
    }

    // Checks whether the frame is valid
    [[nodiscard]] bool is_valid() const {
        return width > 0 && height > 0 && !data.empty();
    }
};

using FramePtr = std::shared_ptr<Frame>;

} // namespace capture
