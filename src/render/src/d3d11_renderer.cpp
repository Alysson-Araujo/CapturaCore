#include "render/d3d11_renderer.hpp"
#include "diagnostics/logger.hpp"
#include "common/error.hpp"
#include "common/result.hpp"
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <cstring>

using captura::Error;
using captura::ErrorCategory;
using captura::Result;

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace capture {

// Vertex structure
struct Vertex {
    float pos[3];
    float tex[2];
};

// Vertex shader source (HLSL)
const char* g_vertex_shader_src = R"(
struct VS_INPUT {
    float3 pos : POSITION;
    float2 tex : TEXCOORD0;
};

struct PS_INPUT {
    float4 pos : SV_POSITION;
    float2 tex : TEXCOORD0;
};

PS_INPUT main(VS_INPUT input) {
    PS_INPUT output;
    output.pos = float4(input.pos, 1.0f);
    output.tex = input.tex;
    return output;
}
)";

// Pixel shader source (HLSL) - with adjustable parameters
const char* g_pixel_shader_src = R"(
Texture2D tex : register(t0);
SamplerState samplerState : register(s0);

cbuffer ImageProcessingParams : register(b0) {
    float enabled;
    float sharpness;
    float contrast;
    float brightness;
    float saturation;
    float3 padding;
};

struct PS_INPUT {
    float4 pos : SV_POSITION;
    float2 tex : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_Target {
    float4 color = tex.Sample(samplerState, input.tex);
    
    // If processing is not enabled, return the original color
    if (enabled < 0.5) {
        return color;
    }
    
    // Sharpening
    if (sharpness > 0.01) {
        float2 texelSize = float2(1.0/1920.0, 1.0/1080.0);
        
        float4 center = color;
        float4 top = tex.Sample(samplerState, input.tex + float2(0, -texelSize.y));
        float4 bottom = tex.Sample(samplerState, input.tex + float2(0, texelSize.y));
        float4 left = tex.Sample(samplerState, input.tex + float2(-texelSize.x, 0));
        float4 right = tex.Sample(samplerState, input.tex + float2(texelSize.x, 0));
        
        float4 edges = (top + bottom + left + right - 4.0 * center);
        color = center - sharpness * edges;
    }
    
    // Contrast
    if (abs(contrast - 1.0) > 0.01) {
        color.rgb = (color.rgb - 0.5) * contrast + 0.5;
    }
    
    // Brightness
    if (abs(brightness - 1.0) > 0.01) {
        color.rgb *= brightness;
    }
    
    // Saturation
    if (abs(saturation - 1.0) > 0.01) {
        float gray = dot(color.rgb, float3(0.299, 0.587, 0.114));
        color.rgb = lerp(float3(gray, gray, gray), color.rgb, saturation);
    }
    
    // Clamp
    color = saturate(color);
    
    return color;
}
)";

D3D11Renderer::D3D11Renderer() {
    LOG_DEBUG("D3D11Renderer criado");
}

D3D11Renderer::~D3D11Renderer() {
    cleanup();
}

Result<void> D3D11Renderer::initialize(void* window_handle, uint32_t width, uint32_t height) {
    LOG_INFO("Inicializando D3D11Renderer ({}x{})", width, height);
    
    if (initialized_) {
        cleanup();
    }
    
    hwnd_ = static_cast<HWND>(window_handle);
    width_ = width;
    height_ = height;
    
    // Creates the D3D11 device
    auto result = create_device();
    if (result.isErr()) return result;
    
    // Creates the swap chain
    result = create_swap_chain(window_handle, width, height);
    if (result.isErr()) return result;
    
    // Creates the render target
    result = create_render_target();
    if (result.isErr()) return result;
    
    // Creates the shaders
    result = create_shaders();
    if (result.isErr()) return result;
    
    // Creates the buffers
    result = create_buffers();
    if (result.isErr()) return result;
    
    initialized_ = true;
    LOG_INFO("D3D11Renderer inicializado com sucesso");
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::create_device() {
    // First, try to select the best GPU (dedicated)
    ComPtr<IDXGIAdapter1> selectedAdapter;
    auto adapterResult = select_best_adapter(selectedAdapter);
    
    if (adapterResult.isOk() && selectedAdapter) {
        DXGI_ADAPTER_DESC1 desc;
        selectedAdapter->GetDesc1(&desc);
        
        // Converts the name from wide string to string
        char adapterName[128];
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, adapterName, sizeof(adapterName), nullptr, nullptr);
        
        LOG_INFO("GPU selecionada: {} (VRAM dedicada: {} MB)", 
                 adapterName, desc.DedicatedVideoMemory / (1024 * 1024));
        
        adapter_ = selectedAdapter;
    } else {
        LOG_WARN("Não foi possível selecionar GPU específica, usando adaptador padrão");
    }
    
    UINT create_device_flags = 0;
#ifdef _DEBUG
    create_device_flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    
    D3D_FEATURE_LEVEL feature_levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0,
    };
    
    D3D_FEATURE_LEVEL feature_level;
    
    HRESULT hr;
    
    if (adapter_) {
        // Uses the selected GPU (offboard)
        hr = D3D11CreateDevice(
            adapter_.Get(),             // Selected GPU
            D3D_DRIVER_TYPE_UNKNOWN,    // Use provided adapter
            nullptr,                    // Software rasterizer
            create_device_flags,
            feature_levels,
            ARRAYSIZE(feature_levels),
            D3D11_SDK_VERSION,
            &device_,
            &feature_level,
            &context_
        );
    } else {
        // Fallback to the default adapter
        hr = D3D11CreateDevice(
            nullptr,                    // Default adapter
            D3D_DRIVER_TYPE_HARDWARE,   // Hardware acceleration
            nullptr,                    // Software rasterizer
            create_device_flags,
            feature_levels,
            ARRAYSIZE(feature_levels),
            D3D11_SDK_VERSION,
            &device_,
            &feature_level,
            &context_
        );
    }
    
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar D3D11 device",
                  "Não foi possível inicializar o sistema de renderização 3D"));
    }
    
    LOG_DEBUG("D3D11 device criado com sucesso (feature level: 0x{:X})", feature_level);
    return Result<void>::ok();
}

Result<void> D3D11Renderer::select_best_adapter(ComPtr<IDXGIAdapter1>& adapter) {
    LOG_DEBUG("Enumerando GPUs disponíveis...");
    
    ComPtr<IDXGIFactory1> factory;
    HRESULT hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar DXGI Factory",
                  "Não foi possível enumerar GPUs"));
    }
    
    ComPtr<IDXGIAdapter1> currentAdapter;
    SIZE_T maxDedicatedMemory = 0;
    ComPtr<IDXGIAdapter1> bestAdapter;
    
    for (UINT i = 0; factory->EnumAdapters1(i, &currentAdapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc;
        currentAdapter->GetDesc1(&desc);
        
        // Converte o nome para log
        char adapterName[128];
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, adapterName, sizeof(adapterName), nullptr, nullptr);
        
        LOG_DEBUG("GPU {}: {} (VRAM dedicada: {} MB, Compartilhada: {} MB, Flags: 0x{:X})",
                 i, adapterName,
                 desc.DedicatedVideoMemory / (1024 * 1024),
                 desc.SharedSystemMemory / (1024 * 1024),
                 desc.Flags);
        
        // Ignora adaptadores de software e remote display
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
            LOG_DEBUG("  -> Ignorado (software adapter)");
            continue;
        }
        
        // Prioriza GPUs com mais VRAM dedicada (geralmente a offboard)
        if (desc.DedicatedVideoMemory > maxDedicatedMemory) {
            maxDedicatedMemory = desc.DedicatedVideoMemory;
            bestAdapter = currentAdapter;
            
            LOG_DEBUG("  -> Nova melhor GPU encontrada!");
        }
        
        currentAdapter.Reset();
    }
    
    if (bestAdapter) {
        adapter = bestAdapter;
        return Result<void>::ok();
    }
    
    return Result<void>::err(
        Error(ErrorCategory::System, 0,
              "Nenhuma GPU adequada encontrada",
              "Sistema não possui GPU compatível"));
}

Result<void> D3D11Renderer::create_swap_chain(void* window_handle, uint32_t width, uint32_t height) {
    // Gets the DXGI factory from the device
    ComPtr<IDXGIDevice> dxgi_device;
    HRESULT hr = device_.As(&dxgi_device);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter IDXGIDevice",
                  "Erro interno de renderização"));
    }
    
    ComPtr<IDXGIAdapter> dxgi_adapter;
    hr = dxgi_device->GetAdapter(&dxgi_adapter);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter IDXGIAdapter",
                  "Erro interno de renderização"));
    }
    
    ComPtr<IDXGIFactory> dxgi_factory;
    hr = dxgi_adapter->GetParent(IID_PPV_ARGS(&dxgi_factory));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter IDXGIFactory",
                  "Erro interno de renderização"));
    }
    
    // Configures the swap chain
    DXGI_SWAP_CHAIN_DESC swap_chain_desc = {};
    swap_chain_desc.BufferCount = 2;
    swap_chain_desc.BufferDesc.Width = width;
    swap_chain_desc.BufferDesc.Height = height;
    swap_chain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_chain_desc.BufferDesc.RefreshRate.Numerator = 60;
    swap_chain_desc.BufferDesc.RefreshRate.Denominator = 1;
    swap_chain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_chain_desc.OutputWindow = static_cast<HWND>(window_handle);
    swap_chain_desc.SampleDesc.Count = 1;
    swap_chain_desc.SampleDesc.Quality = 0;
    swap_chain_desc.Windowed = TRUE;
    swap_chain_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    
    hr = dxgi_factory->CreateSwapChain(device_.Get(), &swap_chain_desc, &swap_chain_);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar swap chain",
                    "Não foi possível criar a superfície de renderização"));
    }
    
    // Disables Alt+Enter for fullscreen
    dxgi_factory->MakeWindowAssociation(static_cast<HWND>(window_handle), DXGI_MWA_NO_ALT_ENTER);
    
    LOG_DEBUG("Swap chain criado com sucesso");
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::create_render_target() {
    // Gets the swap chain back buffer
    ComPtr<ID3D11Texture2D> back_buffer;
    HRESULT hr = swap_chain_->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao obter back buffer",
                    "Erro interno de renderização"));
    }
    
    // Creates the render target view
    hr = device_->CreateRenderTargetView(back_buffer.Get(), nullptr, &render_target_view_);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar render target view",
                    "Erro interno de renderização"));
    }
    
    LOG_DEBUG("Render target criado com sucesso");
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::create_shaders() {
    HRESULT hr;
    ComPtr<ID3DBlob> vs_blob;
    ComPtr<ID3DBlob> ps_blob;
    ComPtr<ID3DBlob> error_blob;
    
    // Compiles the vertex shader
    hr = D3DCompile(
        g_vertex_shader_src,
        strlen(g_vertex_shader_src),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "vs_5_0",
        0,
        0,
        &vs_blob,
        &error_blob
    );
    
    if (FAILED(hr)) {
        if (error_blob) {
            LOG_ERROR("Vertex shader compilation error: {}", 
                     static_cast<const char*>(error_blob->GetBufferPointer()));
        }
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao compilar vertex shader",
                    "Erro interno de renderização"));
    }
    
    // Creates the vertex shader
    hr = device_->CreateVertexShader(
        vs_blob->GetBufferPointer(),
        vs_blob->GetBufferSize(),
        nullptr,
        &vertex_shader_
    );
    
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar vertex shader",
                    "Erro interno de renderização"));
    }
    
    // Compiles the pixel shader
    hr = D3DCompile(
        g_pixel_shader_src,
        strlen(g_pixel_shader_src),
        nullptr,
        nullptr,
        nullptr,
        "main",
        "ps_5_0",
        0,
        0,
        &ps_blob,
        &error_blob
    );
    
    if (FAILED(hr)) {
        if (error_blob) {
            LOG_ERROR("Pixel shader compilation error: {}", 
                     static_cast<const char*>(error_blob->GetBufferPointer()));
        }
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao compilar pixel shader",
                    "Erro interno de renderização"));
    }
    
    // Creates the pixel shader
    hr = device_->CreatePixelShader(
        ps_blob->GetBufferPointer(),
        ps_blob->GetBufferSize(),
        nullptr,
        &pixel_shader_
    );
    
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar pixel shader",
                    "Erro interno de renderização"));
    }
    
    // Creates the input layout
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    
    hr = device_->CreateInputLayout(
        layout,
        ARRAYSIZE(layout),
        vs_blob->GetBufferPointer(),
        vs_blob->GetBufferSize(),
        &input_layout_
    );
    
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar input layout",
                    "Erro interno de renderização"));
    }
    
    LOG_DEBUG("Shaders criados com sucesso");
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::create_buffers() {
    // Creates the vertex buffer for a fullscreen quad
    // Note: texture Y coordinates are flipped to correct DirectShow orientation
    Vertex vertices[] = {
        { { -1.0f,  1.0f, 0.0f }, { 0.0f, 1.0f } },  // Top-left
        { {  1.0f,  1.0f, 0.0f }, { 1.0f, 1.0f } },  // Top-right
        { { -1.0f, -1.0f, 0.0f }, { 0.0f, 0.0f } },  // Bottom-left
        { {  1.0f, -1.0f, 0.0f }, { 1.0f, 0.0f } },  // Bottom-right
    };
    
    D3D11_BUFFER_DESC buffer_desc = {};
    buffer_desc.Usage = D3D11_USAGE_DEFAULT;
    buffer_desc.ByteWidth = sizeof(vertices);
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    
    D3D11_SUBRESOURCE_DATA init_data = {};
    init_data.pSysMem = vertices;
    
    HRESULT hr = device_->CreateBuffer(&buffer_desc, &init_data, &vertex_buffer_);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar vertex buffer",
                    "Erro interno de renderização"));
    }
    
    // Creates the sampler state tuned for low-latency preview
    D3D11_SAMPLER_DESC sampler_desc = {};
    sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler_desc.MaxAnisotropy = 1;
    sampler_desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler_desc.MinLOD = 0;
    sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
    
    hr = device_->CreateSamplerState(&sampler_desc, &sampler_state_);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar sampler state",
                    "Erro interno de renderização"));
    }
    
    // Creates the constant buffer for image processing parameters
    D3D11_BUFFER_DESC cb_desc = {};
    cb_desc.Usage = D3D11_USAGE_DYNAMIC;
    cb_desc.ByteWidth = sizeof(ImageProcessingParams);
    cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    
    hr = device_->CreateBuffer(&cb_desc, nullptr, &params_buffer_);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao criar constant buffer",
                    "Erro interno de renderização"));
    }
    
    // Initializes with default values (processing disabled)
    processing_params_.enabled = 0.0f;
    processing_params_.sharpness = 0.0f;
    processing_params_.contrast = 1.0f;
    processing_params_.brightness = 1.0f;
    processing_params_.saturation = 1.0f;
    
    LOG_DEBUG("Buffers criados com sucesso");
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::update_texture(const FramePtr& frame) {
    if (!frame || !frame->is_valid()) {
        return Result<void>::err(Error(ErrorCategory::Render, 0,
                    "Frame inválido",
                    "O frame fornecido não é válido"));
    }
    
    // Creates or recreates the texture if needed
    if (!video_texture_ || 
        frame->width != width_ || 
        frame->height != height_) {
        
        video_texture_.Reset();
        video_texture_view_.Reset();
        
        D3D11_TEXTURE2D_DESC tex_desc = {};
        tex_desc.Width = frame->width;
        tex_desc.Height = frame->height;
        tex_desc.MipLevels = 1;
        tex_desc.ArraySize = 1;
        tex_desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;  // BGRA format (DirectShow default)
        tex_desc.SampleDesc.Count = 1;
        tex_desc.Usage = D3D11_USAGE_DYNAMIC;
        tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        tex_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        
        HRESULT hr = device_->CreateTexture2D(&tex_desc, nullptr, &video_texture_);
        if (FAILED(hr)) {
            return Result<void>::err(Error(ErrorCategory::System, hr,
                        "Falha ao criar video texture",
                        "Erro ao processar o vídeo"));
        }
        
        // Creates the shader resource view
        hr = device_->CreateShaderResourceView(video_texture_.Get(), nullptr, &video_texture_view_);
        if (FAILED(hr)) {
            return Result<void>::err(Error(ErrorCategory::System, hr,
                        "Falha ao criar shader resource view",
                        "Erro ao processar o vídeo"));
        }
        
        LOG_DEBUG("Video texture criada: {}x{}", frame->width, frame->height);
    }
    
    // Updates the texture data
    D3D11_MAPPED_SUBRESOURCE mapped_resource;
    HRESULT hr = context_->Map(video_texture_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
    if (FAILED(hr)) {
        return Result<void>::err(Error(ErrorCategory::System, hr,
                    "Falha ao mapear video texture",
                    "Erro ao processar o vídeo"));
    }
    
    // Copies/expands the frame data to BGRA for the GPU texture.
    const uint8_t* src = frame->data.data();
    uint8_t* dst = static_cast<uint8_t*>(mapped_resource.pData);

    if (frame->stride >= frame->width * 4) {
        // Fast path when incoming data is already 32bpp BGRA-compatible.
        const uint32_t copy_bytes = static_cast<uint32_t>(frame->width) * 4;
        for (uint32_t y = 0; y < frame->height; ++y) {
            std::memcpy(dst, src, copy_bytes);
            src += frame->stride;
            dst += mapped_resource.RowPitch;
        }
    } else if (frame->stride >= frame->width * 3) {
        for (uint32_t y = 0; y < frame->height; ++y) {
            const uint8_t* src_row = src;
            uint8_t* dst_row = dst;

            for (uint32_t x = 0; x < frame->width; ++x) {
                // RGB24/BGR24 -> BGRA
                dst_row[0] = src_row[0];
                dst_row[1] = src_row[1];
                dst_row[2] = src_row[2];
                dst_row[3] = 255;

                src_row += 3;
                dst_row += 4;
            }

            src += frame->stride;
            dst += mapped_resource.RowPitch;
        }
    } else {
        context_->Unmap(video_texture_.Get(), 0);
        return Result<void>::err(Error(
            ErrorCategory::Render,
            0,
            "Formato de frame não suportado",
            "Formato de vídeo não compatível para renderização em tempo real"
        ));
    }
    
    context_->Unmap(video_texture_.Get(), 0);
    return Result<void>::ok();;
}

Result<void> D3D11Renderer::render(const FramePtr& frame) {
    if (!initialized_) {
        return Result<void>::err(Error(ErrorCategory::Render, 0,
                    "Renderizador não inicializado",
                    "É necessário inicializar o renderizador antes de renderizar"));
    }
    
    // Updates the texture with the frame
    auto result = update_texture(frame);
    if (result.isErr()) return result;
    
    // Configures the viewport
    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(width_);
    viewport.Height = static_cast<float>(height_);
    viewport.MaxDepth = 1.0f;
    
    context_->RSSetViewports(1, &viewport);
    
    // Clears the render target
    float clear_color[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    context_->ClearRenderTargetView(render_target_view_.Get(), clear_color);
    
    // Configures the render target
    context_->OMSetRenderTargets(1, render_target_view_.GetAddressOf(), nullptr);
    
    // Configures the input assembler
    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    context_->IASetVertexBuffers(0, 1, vertex_buffer_.GetAddressOf(), &stride, &offset);
    context_->IASetInputLayout(input_layout_.Get());
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    
    // Configures the shaders
    context_->VSSetShader(vertex_shader_.Get(), nullptr, 0);
    context_->PSSetShader(pixel_shader_.Get(), nullptr, 0);
    
    // Configures the texture and sampler
    context_->PSSetShaderResources(0, 1, video_texture_view_.GetAddressOf());
    context_->PSSetSamplers(0, 1, sampler_state_.GetAddressOf());
    
    // Updates the constant buffer with processing parameters
    D3D11_MAPPED_SUBRESOURCE mapped_cb;
    HRESULT hr = context_->Map(params_buffer_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_cb);
    if (SUCCEEDED(hr)) {
        memcpy(mapped_cb.pData, &processing_params_, sizeof(ImageProcessingParams));
        context_->Unmap(params_buffer_.Get(), 0);
        context_->PSSetConstantBuffers(0, 1, params_buffer_.GetAddressOf());
    }
    
    // Draws
    context_->Draw(4, 0);
    
    return Result<void>::ok();
}

Result<void> D3D11Renderer::present() {
    if (!swap_chain_) {
        return Result<void>::err(
            Error(ErrorCategory::Render, 0,
                  "Swap chain não inicializado",
                  "Erro interno de renderização"));
    }
    
    HRESULT hr = swap_chain_->Present(vsync_enabled_ ? 1 : 0, 0);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao apresentar frame",
                  "Erro ao exibir o vídeo"));
    }
    
    return Result<void>::ok();
}

Result<void> D3D11Renderer::resize(uint32_t width, uint32_t height) {
    if (!initialized_) {
        return Result<void>::err(
            Error(ErrorCategory::Render, 0,
                  "Renderizador não inicializado",
                  "É necessário inicializar o renderizador antes de redimensionar"));
    }
    
    LOG_INFO("Redimensionando renderizador: {}x{}", width, height);
    
    width_ = width;
    height_ = height;
    
    // Clears the render target before resizing
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    render_target_view_.Reset();
    
    // Resizes the swap chain
    HRESULT hr = swap_chain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao redimensionar swap chain",
                  "Erro ao redimensionar a janela"));
    }
    
    // Recreates the render target
    return create_render_target();
}

void D3D11Renderer::cleanup() {
    LOG_DEBUG("Limpando recursos do D3D11Renderer");
    
    // Clears all references
    if (context_) {
        context_->ClearState();
        context_->Flush();
    }
    
    sampler_state_.Reset();
    params_buffer_.Reset();
    vertex_buffer_.Reset();
    input_layout_.Reset();
    pixel_shader_.Reset();
    vertex_shader_.Reset();
    video_texture_view_.Reset();
    video_texture_.Reset();
    render_target_view_.Reset();
    swap_chain_.Reset();
    context_.Reset();
    device_.Reset();
    
    initialized_ = false;
}

bool D3D11Renderer::is_initialized() const {
    return initialized_;
}

void D3D11Renderer::set_image_processing(const ImageProcessingParams& params) {
    processing_params_ = params;
    LOG_DEBUG("Parâmetros de processamento atualizados: enabled={}, sharpness={}, contrast={}, brightness={}, saturation={}",
              params.enabled, params.sharpness, params.contrast, params.brightness, params.saturation);
}

void D3D11Renderer::set_vsync_enabled(bool enabled) {
    vsync_enabled_ = enabled;
    LOG_INFO("Renderer VSync {}", enabled ? "enabled" : "disabled");
}

bool D3D11Renderer::vsync_enabled() const {
    return vsync_enabled_;
}

} // namespace capture
