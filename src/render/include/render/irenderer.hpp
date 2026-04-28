#pragma once

#include "common/result.hpp"
#include "common/error.hpp"
#include "pipeline/frame.hpp"
#include <cstdint>

namespace capture {

using captura::Result;
using captura::Error;

/**
 * @brief Image processing parameters
 */
struct ImageProcessingParams {
    float enabled;        // 0.0 or 1.0
    float sharpness;      // 0.0 to 1.0
    float contrast;       // 0.5 to 2.0
    float brightness;     // 0.5 to 2.0
    float saturation;     // 0.0 to 2.0
    float padding[3];     // Alignment for constant buffer (16 bytes)
};

/**
 * @brief Interface for video rendering
 */
class IRenderer {
public:
    virtual ~IRenderer() = default;

    /**
     * @brief Initializes the renderer
     * @param window_handle Window handle where rendering occurs (HWND on Windows)
     * @param width Width of the render area
     * @param height Height of the render area
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> initialize(void* window_handle, uint32_t width, uint32_t height) = 0;

    /**
     * @brief Renders a frame
     * @param frame Frame to render
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> render(const FramePtr& frame) = 0;

    /**
     * @brief Resizes the render area
     * @param width New width
     * @param height New height
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> resize(uint32_t width, uint32_t height) = 0;

    /**
     * @brief Presents the rendered frame on screen
     * @return Empty Result on success, or Error on failure
     */
    virtual Result<void> present() = 0;

    /**
     * @brief Sets the image processing parameters
     * @param params Processing parameters
     */
    virtual void set_image_processing(const ImageProcessingParams& params) = 0;

    /**
     * @brief Enables or disables vertical sync during present
     * @param enabled true to sync to monitor refresh, false for uncapped present
     */
    virtual void set_vsync_enabled(bool enabled) = 0;

    /**
     * @brief Returns whether vertical sync is enabled
     */
    [[nodiscard]] virtual bool vsync_enabled() const = 0;

    /**
     * @brief Releases the renderer resources
     */
    virtual void cleanup() = 0;

    /**
     * @brief Checks whether the renderer is initialized
     */
    [[nodiscard]] virtual bool is_initialized() const = 0;
};

} // namespace capture
