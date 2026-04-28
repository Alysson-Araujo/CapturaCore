#pragma once

#include "render/irenderer.hpp"
#include <d3d11.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace capture {

/**
 * @brief Renderer using Direct3D 11
 */
class D3D11Renderer : public IRenderer {
public:
    D3D11Renderer();
    ~D3D11Renderer() override;

    Result<void> initialize(void* window_handle, uint32_t width, uint32_t height) override;
    Result<void> render(const FramePtr& frame) override;
    Result<void> resize(uint32_t width, uint32_t height) override;
    Result<void> present() override;
    void set_image_processing(const ImageProcessingParams& params) override;
    void set_vsync_enabled(bool enabled) override;
    [[nodiscard]] bool vsync_enabled() const override;
    void cleanup() override;
    [[nodiscard]] bool is_initialized() const override;

private:
    // Creates the D3D11 resources
    Result<void> create_device();
    Result<void> select_best_adapter(ComPtr<IDXGIAdapter1>& adapter);
    Result<void> create_swap_chain(void* window_handle, uint32_t width, uint32_t height);
    Result<void> create_render_target();
    Result<void> create_shaders();
    Result<void> create_buffers();
    
    // Updates the texture with frame data
    Result<void> update_texture(const FramePtr& frame);

    // D3D11 resources
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain> swap_chain_;
    ComPtr<ID3D11RenderTargetView> render_target_view_;
    ComPtr<IDXGIAdapter1> adapter_;  // Selected adapter (GPU)
    
    // Texture for the video frame
    ComPtr<ID3D11Texture2D> video_texture_;
    ComPtr<ID3D11ShaderResourceView> video_texture_view_;
    
    // Shaders and pipeline
    ComPtr<ID3D11VertexShader> vertex_shader_;
    ComPtr<ID3D11PixelShader> pixel_shader_;
    ComPtr<ID3D11InputLayout> input_layout_;
    ComPtr<ID3D11Buffer> vertex_buffer_;
    ComPtr<ID3D11SamplerState> sampler_state_;
    ComPtr<ID3D11Buffer> params_buffer_;  // Constant buffer for parameters
    
    // Processing parameters
    ImageProcessingParams processing_params_;
    
    // State
    bool initialized_{false};
    uint32_t width_{0};
    uint32_t height_{0};
    HWND hwnd_{nullptr};
    bool vsync_enabled_{false};
};

} // namespace capture
