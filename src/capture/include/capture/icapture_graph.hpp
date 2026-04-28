#pragma once

#include "common/result.hpp"
#include "common/error.hpp"
#include "core/device_info.hpp"
#include "core/capture_format.hpp"
#include "pipeline/frame.hpp"
#include <functional>
#include <memory>
#include <vector>
#include <cstdint>

namespace capture {

using captura::Result;
using captura::Error;

/**
 * @brief Callback invoked when a new frame is captured
 * @param frame Captured frame
 */
using FrameCallback = std::function<void(FramePtr frame)>;

/**
 * @brief Callback invoked when a new audio sample buffer is captured
 * @param data PCM audio data
 * @param sampleRate Audio sample rate in Hz
 * @param channels Number of channels
 * @param bitsPerSample Bit depth per sample
 */
using AudioSampleCallback = std::function<void(const std::vector<uint8_t>& data,
                                               uint32_t sampleRate,
                                               uint16_t channels,
                                               uint16_t bitsPerSample)>;

/**
 * @brief Interface for a video capture graph
 * 
 * Represents a video capture session for a specific device.
 * Responsible for building and managing the DirectShow filter graph.
 */
class ICaptureGraph {
public:
    virtual ~ICaptureGraph() = default;

    /**
     * @brief Builds the capture graph for the specified device and format
     * @param device Device information
     * @param format Desired capture format
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> build(const captura::DeviceInfo& device, 
                               const captura::CaptureFormat& format) = 0;

    /**
     * @brief Starts video capture
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> start() = 0;

    /**
     * @brief Stops video capture
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> stop() = 0;

    /**
     * @brief Checks whether capture is active
     * @return true if capturing, false otherwise
     */
    [[nodiscard]] virtual bool is_running() const = 0;

    /**
     * @brief Sets the callback used to receive frames
     * @param callback Function called when a new frame is available
     */
    virtual void set_frame_callback(FrameCallback callback) = 0;

    /**
     * @brief Sets the callback used to receive audio sample buffers
     * @param callback Function called when a new audio sample buffer is available
     */
    virtual void set_audio_callback(AudioSampleCallback callback) = 0;

    /**
     * @brief Gets the current capture format
     * @return Configured capture format
     */
    [[nodiscard]] virtual const captura::CaptureFormat& get_format() const = 0;

    /**
     * @brief Gets the device information
     * @return Configured device information
     */
    [[nodiscard]] virtual const captura::DeviceInfo& get_device() const = 0;
};

using CaptureGraphPtr = std::unique_ptr<ICaptureGraph>;

} // namespace capture
