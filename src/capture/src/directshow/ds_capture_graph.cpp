#include "capture/directshow/ds_capture_graph.hpp"
#include "diagnostics/logger.hpp"
#include <initguid.h>
#include <amvideo.h>
#include <dvdmedia.h>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cctype>
#include <limits>
#include <comdef.h>

using captura::Result;
using captura::Error;
using captura::ErrorCategory;
using capture::Frame;
using capture::FramePtr;

// DirectShow GUIDs for Sample Grabber (deprecated but still functional)
DEFINE_GUID(CLSID_SampleGrabber, 0xc1f400a0, 0x3f08, 0x11d3, 0x9f, 0x0b, 0x00, 0x60, 0x08, 0x03, 0x9e, 0x37);
DEFINE_GUID(CLSID_NullRenderer, 0xc1f400a4, 0x3f08, 0x11d3, 0x9f, 0x0b, 0x00, 0x60, 0x08, 0x03, 0x9e, 0x37);
DEFINE_GUID(CLSID_AudioRender, 0xe30629d1, 0x27e5, 0x11ce, 0x87, 0x5d, 0x00, 0x60, 0x08, 0xcb, 0x78, 0x06);
DEFINE_GUID(CLSID_DSoundRender, 0x79376820, 0x07d0, 0x11cf, 0xa2, 0x4d, 0x00, 0x20, 0xaf, 0xd7, 0x97, 0x67);
DEFINE_GUID(IID_ISampleGrabber, 0x6b652fff, 0x11fe, 0x4fce, 0x92, 0xad, 0x02, 0x66, 0xb5, 0xd7, 0xc7, 0x8f);
DEFINE_GUID(IID_ISampleGrabberCB, 0x0579154a, 0x2b53, 0x4994, 0xb0, 0xd0, 0xe7, 0x73, 0x14, 0x8e, 0xff, 0x85);

namespace capture {

namespace {

std::string normalize_name(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char c) {
        return !std::isalnum(c) && !std::isspace(c);
    }), value.end());

    return value;
}

} // namespace

// Helper for clear AM_MEDIA_TYPE
static void FreeMediaType(AM_MEDIA_TYPE& mt) {
    if (mt.cbFormat != 0) {
        CoTaskMemFree(mt.pbFormat);
        mt.cbFormat = 0;
        mt.pbFormat = nullptr;
    }
    if (mt.pUnk != nullptr) {
        mt.pUnk->Release();
        mt.pUnk = nullptr;
    }
}

// ============================================================================
// SampleGrabberCallback Implementation
// ============================================================================

SampleGrabberCallback::SampleGrabberCallback(FrameCallback callback)
    : frame_callback_(std::move(callback))
{
    LOG_DEBUG("SampleGrabberCallback criado");
}

STDMETHODIMP SampleGrabberCallback::QueryInterface(REFIID riid, void** ppv) {
    if (!ppv) return E_POINTER;
    
    if (riid == IID_IUnknown) {
        *ppv = static_cast<IUnknown*>(this);
    } else if (riid == IID_ISampleGrabberCB) {
        *ppv = static_cast<ISampleGrabberCB*>(this);
    } else {
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    
    AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) SampleGrabberCallback::AddRef() {
    return ++ref_count_;
}

STDMETHODIMP_(ULONG) SampleGrabberCallback::Release() {
    ULONG count = --ref_count_;
    if (count == 0) {
        delete this;
    }
    return count;
}

STDMETHODIMP SampleGrabberCallback::SampleCB(double time, IMediaSample* sample) {
    // Not used - we use BufferCB instead
    return E_NOTIMPL;
}

// ============================================================================
// AudioSampleGrabberCallback Implementation
// ============================================================================

AudioSampleGrabberCallback::AudioSampleGrabberCallback(AudioSampleCallback callback)
    : audio_callback_(std::move(callback))
{
    LOG_DEBUG("AudioSampleGrabberCallback created");
}

STDMETHODIMP AudioSampleGrabberCallback::QueryInterface(REFIID riid, void** ppv) {
    if (!ppv) return E_POINTER;

    if (riid == IID_IUnknown) {
        *ppv = static_cast<IUnknown*>(this);
    } else if (riid == IID_ISampleGrabberCB) {
        *ppv = static_cast<ISampleGrabberCB*>(this);
    } else {
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) AudioSampleGrabberCallback::AddRef() {
    return ++ref_count_;
}

STDMETHODIMP_(ULONG) AudioSampleGrabberCallback::Release() {
    ULONG count = --ref_count_;
    if (count == 0) {
        delete this;
    }
    return count;
}

STDMETHODIMP AudioSampleGrabberCallback::SampleCB(double time, IMediaSample* sample) {
    (void)time;
    (void)sample;
    return E_NOTIMPL;
}

STDMETHODIMP AudioSampleGrabberCallback::BufferCB(double time, BYTE* buffer, long length) {
    (void)time;

    if (!buffer || length <= 0 || !audio_callback_) {
        return S_OK;
    }

    std::vector<uint8_t> pcm(static_cast<size_t>(length));
    std::memcpy(pcm.data(), buffer, static_cast<size_t>(length));
    audio_callback_(pcm, sample_rate_, channels_, bits_per_sample_);

    return S_OK;
}

void AudioSampleGrabberCallback::set_format(uint32_t sample_rate, uint16_t channels, uint16_t bits_per_sample) {
    sample_rate_ = sample_rate;
    channels_ = channels;
    bits_per_sample_ = bits_per_sample;

    LOG_INFO("Audio callback format configured: {} Hz, {} ch, {} bits",
             sample_rate, channels, bits_per_sample);
}

STDMETHODIMP SampleGrabberCallback::BufferCB(double time, BYTE* buffer, long length) {
    if (!buffer || length <= 0 || !frame_callback_) {
        return S_OK;
    }

    try {
        // Creates a new frame
        auto frame = std::make_shared<Frame>(width_, height_, stride_, pixel_format_);
        frame->frame_number = frame_number_++;
        
        // Copies the buffer data
        if (static_cast<size_t>(length) <= frame->data.size()) {
            std::memcpy(frame->data.data(), buffer, length);
        } else {
            LOG_WARN("Buffer maior que esperado: {} > {}", length, frame->data.size());
            std::memcpy(frame->data.data(), buffer, frame->data.size());
        }
        
        // Calls the callback
        frame_callback_(frame);
        
    } catch (const std::exception& e) {
        LOG_ERROR("Erro ao processar frame: {}", e.what());
    }
    
    return S_OK;
}

void SampleGrabberCallback::set_format(uint32_t width, uint32_t height, 
                                      uint32_t stride, uint32_t pixel_format) {
    width_ = width;
    height_ = height;
    stride_ = stride;
    pixel_format_ = pixel_format;
    
    LOG_DEBUG("Formato do callback configurado: {}x{}, stride={}, format={}",
              width, height, stride, pixel_format);
}

// ============================================================================
// DSCaptureGraph Implementation
// ============================================================================

DSCaptureGraph::DSCaptureGraph() {
    LOG_DEBUG("DSCaptureGraph criado");
}

DSCaptureGraph::~DSCaptureGraph() {
    if (is_running()) {
        stop();
    }
    cleanup();
}

Result<void> DSCaptureGraph::build(const captura::DeviceInfo& device, 
                                   const captura::CaptureFormat& format) {
    LOG_INFO("Construindo grafo de captura para dispositivo: {}", device.friendlyName);
    
    // Saves the information
    device_ = device;
    format_ = format;
    
    // Cleans up the previous graph if it exists
    cleanup();
    
    // Builds the new graph
    auto result = build_graph();
    if (result.isErr()) {
        cleanup();
        return result;
    }
    
    // Configures the format
    result = configure_format();
    if (result.isErr()) {
        cleanup();
        return result;
    }

    // Configures negotiated audio format if audio path exists
    result = configure_audio_format();
    if (result.isErr()) {
        LOG_WARN("Audio format configuration failed: {}", result.error().message);
    }
    
    LOG_INFO("Grafo de captura construído com sucesso");
    return Result<void>::ok();
}

Result<void> DSCaptureGraph::build_graph() {
    HRESULT hr;
    
    // Creates the Graph Builder
    hr = CoCreateInstance(CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&graph_builder_));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar FilterGraph",
                  "Não foi possível inicializar o sistema de captura"));
    }
    
    // Creates the Capture Graph Builder
    hr = CoCreateInstance(CLSID_CaptureGraphBuilder2, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&capture_graph_builder_));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar CaptureGraphBuilder2",
                  "Não foi possível inicializar o sistema de captura"));
    }
    
    // Configures the Capture Graph Builder to use the Graph Builder
    hr = capture_graph_builder_->SetFiltergraph(graph_builder_.Get());
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao configurar CaptureGraphBuilder",
                  "Não foi possível configurar o sistema de captura"));
    }

    // Gets IMediaControl
    hr = graph_builder_.As(&media_control_);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter IMediaControl",
                  "Não foi possível controlar a captura"));
    }

    hr = graph_builder_.As(&basic_audio_);
    if (FAILED(hr)) {
        LOG_WARN("Failed to query IBasicAudio from graph: 0x{:08X}", hr);
    }
    
    // Bind to the device moniker
    ComPtr<IBindCtx> bind_ctx;
    hr = CreateBindCtx(0, &bind_ctx);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar bind context",
                  "Não foi possível acessar o dispositivo"));
    }
    
    ComPtr<IMoniker> moniker;
    ULONG eaten;
    std::wstring device_path_wide(device_.devicePath.begin(), device_.devicePath.end());
    hr = MkParseDisplayName(bind_ctx.Get(), device_path_wide.c_str(), &eaten, &moniker);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao parsear device path",
                  "Não foi possível encontrar o dispositivo"));
    }
    
    hr = moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(&source_filter_));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar source filter",
                  "Não foi possível acessar o dispositivo"));
    }
    
    // Adds the source filter to the graph
    hr = graph_builder_->AddFilter(source_filter_.Get(), L"Source Filter");
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao adicionar source filter ao grafo",
                  "Não foi possível configurar o dispositivo"));
    }

    // Try to locate a separate audio input source that matches this video device.
    audio_source_filter_ = try_find_matching_audio_source_filter();
    if (audio_source_filter_) {
        hr = graph_builder_->AddFilter(audio_source_filter_.Get(), L"Audio Source Filter");
        if (FAILED(hr)) {
            LOG_WARN("Failed to add external audio source filter: 0x{:08X}", hr);
            audio_source_filter_.Reset();
        } else {
            LOG_INFO("Using matched external audio source filter");
        }
    }

    // Creates the Sample Grabber
    hr = CoCreateInstance(CLSID_SampleGrabber, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&sample_grabber_filter_));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar Sample Grabber",
                  "Não foi possível configurar o processamento de vídeo"));
    }
    
    hr = sample_grabber_filter_.As(&sample_grabber_);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter ISampleGrabber",
                  "Não foi possível configurar o processamento de vídeo"));
    }
    
    // Configures the Sample Grabber to use RGB24 or the device format
    AM_MEDIA_TYPE mt;
    ZeroMemory(&mt, sizeof(mt));
    mt.majortype = MEDIATYPE_Video;
    mt.subtype = MEDIASUBTYPE_RGB24;  // We prefer RGB24 to simplify rendering
    mt.formattype = FORMAT_VideoInfo;
    
    hr = sample_grabber_->SetMediaType(&mt);
    if (FAILED(hr)) {
        LOG_WARN("Falha ao configurar RGB24, tentando YUY2");
        mt.subtype = MEDIASUBTYPE_YUY2;
        hr = sample_grabber_->SetMediaType(&mt);
    }
    
    // Creates the callback if it does not exist
    if (!grabber_callback_ && frame_callback_) {
        grabber_callback_ = new SampleGrabberCallback(frame_callback_);
    }
    
    // Configures the callback if it exists
    if (grabber_callback_) {
        hr = sample_grabber_->SetCallback(grabber_callback_.Get(), 1); // 1 = BufferCB
        if (FAILED(hr)) {
            return Result<void>::err(
                Error(ErrorCategory::System, hr,
                      "Falha ao configurar callback",
                      "Não foi possível receber os frames"));
        }
    }
    
    // Disables buffering to reduce latency
    hr = sample_grabber_->SetBufferSamples(FALSE);
    if (FAILED(hr)) {
        LOG_WARN("Falha ao desabilitar buffering");
    }

    hr = sample_grabber_->SetOneShot(FALSE);
    if (FAILED(hr)) {
        LOG_WARN("Falha ao configurar one-shot no sample grabber de vídeo");
    }
    
    // Adds the Sample Grabber to the graph
    hr = graph_builder_->AddFilter(sample_grabber_filter_.Get(), L"Sample Grabber");
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao adicionar Sample Grabber ao grafo",
                  "Não foi possível configurar o processamento de vídeo"));
    }

    // Creates the audio Sample Grabber
    hr = CoCreateInstance(CLSID_SampleGrabber, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&audio_sample_grabber_filter_));
    if (FAILED(hr)) {
        LOG_WARN("Failed to create audio Sample Grabber: 0x{:08X}", hr);
    } else {
        hr = audio_sample_grabber_filter_.As(&audio_sample_grabber_);
        if (FAILED(hr)) {
            LOG_WARN("Failed to get audio ISampleGrabber: 0x{:08X}", hr);
        } else {
            AM_MEDIA_TYPE audio_mt;
            ZeroMemory(&audio_mt, sizeof(audio_mt));
            audio_mt.majortype = MEDIATYPE_Audio;
            audio_mt.subtype = MEDIASUBTYPE_PCM;
            audio_mt.formattype = FORMAT_WaveFormatEx;

            hr = audio_sample_grabber_->SetMediaType(&audio_mt);
            if (FAILED(hr)) {
                LOG_WARN("Failed to set audio sample grabber media type: 0x{:08X}", hr);
            }

            if (!audio_grabber_callback_ && audio_callback_) {
                audio_grabber_callback_ = new AudioSampleGrabberCallback(audio_callback_);
            }

            if (audio_grabber_callback_) {
                hr = audio_sample_grabber_->SetCallback(audio_grabber_callback_.Get(), 1);
                if (FAILED(hr)) {
                    LOG_WARN("Failed to set audio callback: 0x{:08X}", hr);
                }
            }

            hr = audio_sample_grabber_->SetBufferSamples(FALSE);
            if (FAILED(hr)) {
                LOG_WARN("Failed to disable audio sample grabber buffering");
            }

            hr = audio_sample_grabber_->SetOneShot(FALSE);
            if (FAILED(hr)) {
                LOG_WARN("Failed to disable one-shot mode on audio sample grabber");
            }

            hr = graph_builder_->AddFilter(audio_sample_grabber_filter_.Get(), L"Audio Sample Grabber");
            if (FAILED(hr)) {
                LOG_WARN("Failed to add audio sample grabber to graph: 0x{:08X}", hr);
            }
        }
    }
    
    // Creates the Null Renderer (we do not want to render into a window)
    hr = CoCreateInstance(CLSID_NullRenderer, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&null_renderer_));
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao criar Null Renderer",
                  "Não foi possível configurar o sistema de vídeo"));
    }
    
    hr = graph_builder_->AddFilter(null_renderer_.Get(), L"Null Renderer");
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao adicionar Null Renderer ao grafo",
                  "Não foi possível configurar o sistema de vídeo"));
    }
    
    // Applies the desired format to the source filter BEFORE connecting
    auto format_result = apply_format_to_source();
    if (format_result.isErr()) {
        LOG_WARN("Falha ao aplicar formato ao source: {} - Usando formato padrão", 
                 format_result.error().message);
        // Not critical, continue with the device default format
    }
    
    // Connects the filters: Source -> Sample Grabber -> Null Renderer.
    // Prefer PREVIEW pin for low-latency/high-FPS paths, then fallback to CAPTURE.
    hr = capture_graph_builder_->RenderStream(&PIN_CATEGORY_PREVIEW, &MEDIATYPE_Video,
                                              source_filter_.Get(), sample_grabber_filter_.Get(),
                                              null_renderer_.Get());
    if (SUCCEEDED(hr)) {
        LOG_INFO("Video path connected using PREVIEW pin");
    } else {
        LOG_WARN("Failed to connect PREVIEW pin, trying CAPTURE pin: 0x{:08X}", hr);
        hr = capture_graph_builder_->RenderStream(&PIN_CATEGORY_CAPTURE, &MEDIATYPE_Video,
                                                  source_filter_.Get(), sample_grabber_filter_.Get(),
                                                  null_renderer_.Get());
        if (FAILED(hr)) {
            return Result<void>::err(
                Error(ErrorCategory::System, hr,
                      "Falha ao conectar os filtros",
                      "Não foi possível configurar o fluxo de vídeo"));
        }
        LOG_INFO("Video path connected using CAPTURE pin");
    }

    // Use an audio renderer so monitoring is audible.
    hr = CoCreateInstance(CLSID_AudioRender, nullptr, CLSCTX_INPROC_SERVER,
                          IID_PPV_ARGS(&audio_renderer_));
    if (FAILED(hr)) {
        LOG_WARN("Failed to create default audio renderer, trying DirectSound: 0x{:08X}", hr);
        hr = CoCreateInstance(CLSID_DSoundRender, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&audio_renderer_));
    }
    if (FAILED(hr)) {
        LOG_WARN("Failed to create audio monitor renderer, falling back to NullRenderer: 0x{:08X}", hr);
        hr = CoCreateInstance(CLSID_NullRenderer, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&audio_renderer_));
    }

    if (SUCCEEDED(hr) && audio_sample_grabber_filter_) {
        hr = graph_builder_->AddFilter(audio_renderer_.Get(), L"Audio Renderer");
        if (SUCCEEDED(hr)) {
            hr = capture_graph_builder_->RenderStream(
                &PIN_CATEGORY_CAPTURE,
                &MEDIATYPE_Audio,
                audio_source_filter_ ? audio_source_filter_.Get() : source_filter_.Get(),
                audio_sample_grabber_filter_.Get(),
                audio_renderer_.Get()
            );

            if (SUCCEEDED(hr)) {
                LOG_INFO("Audio capture path connected");
            } else {
                LOG_WARN("Unable to connect audio path, continuing video-only mode: 0x{:08X}", hr);
            }
        }
    }

    apply_audio_monitor_state();
    
    LOG_DEBUG("Grafo DirectShow construído com sucesso");
    return Result<void>::ok();
}

Result<void> DSCaptureGraph::apply_format_to_source() {
    LOG_DEBUG("Aplicando formato ao source filter: {}x{} @ {:.2f} fps",
              format_.width, format_.height, format_.frameRate);

    auto try_apply_on_stream_config = [this](IAMStreamConfig* streamConfig,
                                             const char* configName) -> Result<void> {
        int count = 0;
        int size = 0;
        HRESULT hr = streamConfig->GetNumberOfCapabilities(&count, &size);
        if (FAILED(hr) || count <= 0) {
            return Result<void>::err(
                Error(ErrorCategory::System, hr,
                      "Falha ao obter capacidades do stream",
                      "Não foi possível consultar formatos de vídeo"));
        }

        LOG_DEBUG("Buscando formato em {} com {} capacidades", configName, count);

        AM_MEDIA_TYPE* bestMatch = nullptr;
        int bestScore = std::numeric_limits<int>::min();
        const bool requestedHighFps = format_.frameRate >= 59.0;

        for (int i = 0; i < count; ++i) {
            AM_MEDIA_TYPE* mediaType = nullptr;
            VIDEO_STREAM_CONFIG_CAPS caps;
            hr = streamConfig->GetStreamCaps(i, &mediaType,
                                             reinterpret_cast<BYTE*>(&caps));
            if (FAILED(hr) || !mediaType || !mediaType->pbFormat) {
                if (mediaType) {
                    FreeMediaType(*mediaType);
                    CoTaskMemFree(mediaType);
                }
                continue;
            }

            uint32_t width = 0;
            uint32_t height = 0;
            double frameRate = 0.0;

            if (mediaType->formattype == FORMAT_VideoInfo) {
                auto* vih = reinterpret_cast<VIDEOINFOHEADER*>(mediaType->pbFormat);
                width = static_cast<uint32_t>(vih->bmiHeader.biWidth);
                height = static_cast<uint32_t>(abs(vih->bmiHeader.biHeight));
                frameRate = 10000000.0 / vih->AvgTimePerFrame;
            } else if (mediaType->formattype == FORMAT_VideoInfo2) {
                auto* vih2 = reinterpret_cast<VIDEOINFOHEADER2*>(mediaType->pbFormat);
                width = static_cast<uint32_t>(vih2->bmiHeader.biWidth);
                height = static_cast<uint32_t>(abs(vih2->bmiHeader.biHeight));
                frameRate = 10000000.0 / vih2->AvgTimePerFrame;
            } else {
                FreeMediaType(*mediaType);
                CoTaskMemFree(mediaType);
                continue;
            }

            int score = 0;
            const bool candidateHighFps = frameRate >= 59.0;
            if (requestedHighFps) {
                score += candidateHighFps ? 100000 : 0;
            }

            const double fpsDiff = std::abs(frameRate - format_.frameRate);
            if (fpsDiff < 0.1) {
                score += 10000;
            } else if (frameRate > format_.frameRate) {
                score += 8000;
            } else {
                score += 3000;
            }

            if (width == format_.width && height == format_.height) {
                score += 1000;
            } else if (width >= format_.width && height >= format_.height) {
                score += 500;
            } else {
                score += 100;
            }

            if (mediaType->subtype == MEDIASUBTYPE_RGB24 || mediaType->subtype == MEDIASUBTYPE_YUY2) {
                score += 100;
            }

            LOG_DEBUG("{} formato {}: {}x{} @ {:.2f} fps - Score: {}",
                      configName, i, width, height, frameRate, score);

            if (score > bestScore) {
                if (bestMatch) {
                    FreeMediaType(*bestMatch);
                    CoTaskMemFree(bestMatch);
                }
                bestMatch = mediaType;
                bestScore = score;
            } else {
                FreeMediaType(*mediaType);
                CoTaskMemFree(mediaType);
            }
        }

        if (!bestMatch) {
            return Result<void>::err(
                Error(ErrorCategory::Device, 0,
                      "Nenhum formato adequado encontrado",
                      "O dispositivo não suporta a configuração solicitada"));
        }

        uint32_t selectedWidth = 0;
        uint32_t selectedHeight = 0;
        double selectedFps = 0.0;
        if (bestMatch->formattype == FORMAT_VideoInfo) {
            auto* vih = reinterpret_cast<VIDEOINFOHEADER*>(bestMatch->pbFormat);
            selectedWidth = static_cast<uint32_t>(vih->bmiHeader.biWidth);
            selectedHeight = static_cast<uint32_t>(abs(vih->bmiHeader.biHeight));
            selectedFps = 10000000.0 / vih->AvgTimePerFrame;
        } else if (bestMatch->formattype == FORMAT_VideoInfo2) {
            auto* vih2 = reinterpret_cast<VIDEOINFOHEADER2*>(bestMatch->pbFormat);
            selectedWidth = static_cast<uint32_t>(vih2->bmiHeader.biWidth);
            selectedHeight = static_cast<uint32_t>(abs(vih2->bmiHeader.biHeight));
            selectedFps = 10000000.0 / vih2->AvgTimePerFrame;
        }

        LOG_INFO("Aplicando formato ({}): {}x{} @ {:.2f} fps",
                 configName, selectedWidth, selectedHeight, selectedFps);

        hr = streamConfig->SetFormat(bestMatch);
        FreeMediaType(*bestMatch);
        CoTaskMemFree(bestMatch);

        if (FAILED(hr)) {
            return Result<void>::err(
                Error(ErrorCategory::System, hr,
                      "Falha ao aplicar formato",
                      "O dispositivo não suporta o formato solicitado"));
        }

        return Result<void>::ok();
    };

    ComPtr<IAMStreamConfig> captureConfig;
    HRESULT hr = capture_graph_builder_->FindInterface(
        &PIN_CATEGORY_CAPTURE,
        &MEDIATYPE_Video,
        source_filter_.Get(),
        IID_PPV_ARGS(&captureConfig));
    if (SUCCEEDED(hr) && captureConfig) {
        auto result = try_apply_on_stream_config(captureConfig.Get(), "capture pin");
        if (result.isOk()) {
            LOG_DEBUG("Formato aplicado no capture pin");
            return Result<void>::ok();
        }
        LOG_WARN("Falha ao aplicar formato no capture pin: {}", result.error().message);
    }

    ComPtr<IAMStreamConfig> previewConfig;
    hr = capture_graph_builder_->FindInterface(
        &PIN_CATEGORY_PREVIEW,
        &MEDIATYPE_Video,
        source_filter_.Get(),
        IID_PPV_ARGS(&previewConfig));
    if (SUCCEEDED(hr) && previewConfig) {
        auto result = try_apply_on_stream_config(previewConfig.Get(), "preview pin");
        if (result.isOk()) {
            LOG_DEBUG("Formato aplicado no preview pin");
            return Result<void>::ok();
        }
        LOG_WARN("Falha ao aplicar formato no preview pin: {}", result.error().message);
    }

    ComPtr<IEnumPins> enumPins;
    hr = source_filter_->EnumPins(&enumPins);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao enumerar pins do source filter",
                  "Não foi possível configurar o dispositivo"));
    }

    ComPtr<IPin> pin;
    while (enumPins->Next(1, &pin, nullptr) == S_OK) {
        PIN_DIRECTION pinDir;
        pin->QueryDirection(&pinDir);
        if (pinDir != PINDIR_OUTPUT) {
            pin.Reset();
            continue;
        }

        ComPtr<IAMStreamConfig> streamConfig;
        hr = pin->QueryInterface(IID_PPV_ARGS(&streamConfig));
        if (SUCCEEDED(hr) && streamConfig) {
            auto result = try_apply_on_stream_config(streamConfig.Get(), "fallback output pin");
            if (result.isOk()) {
                LOG_DEBUG("Formato aplicado no fallback output pin");
                return Result<void>::ok();
            }
        }

        pin.Reset();
    }

    return Result<void>::err(
        Error(ErrorCategory::Device, 0,
              "Nenhum formato adequado encontrado",
              "O dispositivo não suporta a configuração solicitada"));
}

Result<void> DSCaptureGraph::configure_format() {
    // Gets the format negotiated by the Sample Grabber
    AM_MEDIA_TYPE mt;
    HRESULT hr = sample_grabber_->GetConnectedMediaType(&mt);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao obter formato conectado",
                  "Não foi possível determinar o formato de vídeo"));
    }
    
    if (!mt.pbFormat) {
        FreeMediaType(mt);
        return Result<void>::err(
            Error(ErrorCategory::System, 0,
                  "Formato de mídia inválido",
                  "O formato de vídeo não é suportado"));
    }

    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t pixel_format = 0;
    uint32_t stride = 0;
    double negotiatedFps = 0.0;

    if (mt.formattype == FORMAT_VideoInfo) {
        auto* vih = reinterpret_cast<VIDEOINFOHEADER*>(mt.pbFormat);
        width = static_cast<uint32_t>(vih->bmiHeader.biWidth);
        height = static_cast<uint32_t>(abs(vih->bmiHeader.biHeight));
        pixel_format = static_cast<uint32_t>(vih->bmiHeader.biCompression);
        stride = ((width * vih->bmiHeader.biBitCount + 31) / 32) * 4;
        negotiatedFps = 10000000.0 / vih->AvgTimePerFrame;
    } else if (mt.formattype == FORMAT_VideoInfo2) {
        auto* vih2 = reinterpret_cast<VIDEOINFOHEADER2*>(mt.pbFormat);
        width = static_cast<uint32_t>(vih2->bmiHeader.biWidth);
        height = static_cast<uint32_t>(abs(vih2->bmiHeader.biHeight));
        pixel_format = static_cast<uint32_t>(vih2->bmiHeader.biCompression);
        stride = ((width * vih2->bmiHeader.biBitCount + 31) / 32) * 4;
        negotiatedFps = 10000000.0 / vih2->AvgTimePerFrame;
    } else {
        FreeMediaType(mt);
        return Result<void>::err(
            Error(ErrorCategory::System, 0,
                  "Formato de mídia inválido",
                  "O formato de vídeo conectado não é VideoInfo/VideoInfo2"));
    }
    
    // Updates the local format
    format_.width = width;
    format_.height = height;
    // Note: format_.pixelFormat is PixelFormat enum, not uint32_t
    // We'll keep the basic format from build() and just update dimensions
    
    // Configures the callback with the format
    if (grabber_callback_) {
        grabber_callback_->set_format(width, height, stride, pixel_format);
    }
    
    LOG_INFO("Formato configurado: {}x{} @ {:.2f} fps, stride={}, format=0x{:08X}",
             width, height, negotiatedFps, stride, pixel_format);
    
    FreeMediaType(mt);
    return Result<void>::ok();
}

Result<void> DSCaptureGraph::configure_audio_format() {
    if (!audio_sample_grabber_) {
        return Result<void>::ok();
    }

    AM_MEDIA_TYPE mt;
    HRESULT hr = audio_sample_grabber_->GetConnectedMediaType(&mt);
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Failed to get connected audio media type",
                  "Unable to determine audio capture format"));
    }

    if (mt.formattype != FORMAT_WaveFormatEx || !mt.pbFormat) {
        FreeMediaType(mt);
        return Result<void>::err(
            Error(ErrorCategory::System, 0,
                  "Invalid audio media format",
                  "Captured audio format is not supported"));
    }

    auto* wave = reinterpret_cast<WAVEFORMATEX*>(mt.pbFormat);

    if (audio_grabber_callback_) {
        audio_grabber_callback_->set_format(
            static_cast<uint32_t>(wave->nSamplesPerSec),
            static_cast<uint16_t>(wave->nChannels),
            static_cast<uint16_t>(wave->wBitsPerSample)
        );
    }

    LOG_INFO("Audio configured: {} Hz, {} ch, {} bits",
             wave->nSamplesPerSec, wave->nChannels, wave->wBitsPerSample);

    FreeMediaType(mt);
    return Result<void>::ok();
}

ComPtr<IBaseFilter> DSCaptureGraph::try_find_matching_audio_source_filter() {
    ComPtr<ICreateDevEnum> dev_enum;
    HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, nullptr,
                                  CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dev_enum));
    if (FAILED(hr)) {
        return nullptr;
    }

    ComPtr<IEnumMoniker> enum_moniker;
    hr = dev_enum->CreateClassEnumerator(CLSID_AudioInputDeviceCategory, &enum_moniker, 0);
    if (hr != S_OK || !enum_moniker) {
        return nullptr;
    }

    const std::string target_name = normalize_name(device_.friendlyName);

    ComPtr<IMoniker> moniker;
    while (enum_moniker->Next(1, &moniker, nullptr) == S_OK) {
        ComPtr<IPropertyBag> property_bag;
        hr = moniker->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(&property_bag));
        if (SUCCEEDED(hr)) {
            VARIANT var_name;
            VariantInit(&var_name);

            hr = property_bag->Read(L"FriendlyName", &var_name, nullptr);
            if (SUCCEEDED(hr) && var_name.vt == VT_BSTR && var_name.bstrVal != nullptr) {
                std::string candidate_name = _com_util::ConvertBSTRToString(var_name.bstrVal);
                const std::string normalized_candidate = normalize_name(candidate_name);

                if (!target_name.empty() &&
                    (normalized_candidate.find(target_name) != std::string::npos ||
                     target_name.find(normalized_candidate) != std::string::npos)) {
                    ComPtr<IBaseFilter> audio_filter;
                    hr = moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(&audio_filter));
                    if (SUCCEEDED(hr)) {
                        VariantClear(&var_name);
                        LOG_INFO("Matched audio input device '{}' to video device '{}'",
                                 candidate_name, device_.friendlyName);
                        return audio_filter;
                    }
                }
            }

            VariantClear(&var_name);
        }

        moniker.Reset();
    }

    LOG_INFO("No separate matching audio device found for '{}', using embedded audio path if available",
             device_.friendlyName);
    return nullptr;
}

Result<void> DSCaptureGraph::start() {
    if (is_running_) {
        return Result<void>::err(
            Error(ErrorCategory::Capture, 0,
                  "Captura já está em execução",
                  "A captura de vídeo já foi iniciada"));
    }
    
    if (!media_control_) {
        return Result<void>::err(
            Error(ErrorCategory::Capture, 0,
                  "Grafo não foi construído",
                  "É necessário construir o grafo antes de iniciar"));
    }
    
    LOG_INFO("Iniciando captura de vídeo");
    
    HRESULT hr = media_control_->Run();
    if (FAILED(hr)) {
        return Result<void>::err(
            Error(ErrorCategory::System, hr,
                  "Falha ao iniciar captura",
                  "Não foi possível iniciar a captura de vídeo"));
    }
    
    is_running_ = true;
    LOG_INFO("Captura iniciada com sucesso");
    return Result<void>::ok();
}

Result<void> DSCaptureGraph::stop() {
    if (!is_running_) {
        return Result<void>::ok();
    }
    
    LOG_INFO("Parando captura de vídeo");
    
    if (media_control_) {
        HRESULT hr = media_control_->Stop();
        if (FAILED(hr)) {
            LOG_WARN("Falha ao parar media control: 0x{:08X}", hr);
        }
    }
    
    is_running_ = false;
    LOG_INFO("Captura parada");
    return Result<void>::ok();
}

bool DSCaptureGraph::is_running() const {
    return is_running_;
}

void DSCaptureGraph::set_frame_callback(FrameCallback callback) {
    frame_callback_ = std::move(callback);
    
    // Creates the grabber callback if it does not exist yet
    if (!grabber_callback_ && frame_callback_) {
        grabber_callback_ = new SampleGrabberCallback(frame_callback_);
    }
}

void DSCaptureGraph::set_audio_callback(AudioSampleCallback callback) {
    audio_callback_ = std::move(callback);

    if (!audio_grabber_callback_ && audio_callback_) {
        audio_grabber_callback_ = new AudioSampleGrabberCallback(audio_callback_);
    }
}

void DSCaptureGraph::set_audio_monitor_enabled(bool enabled) {
    audio_monitor_enabled_ = enabled;
    apply_audio_monitor_state();
}

bool DSCaptureGraph::audio_monitor_enabled() const {
    return audio_monitor_enabled_;
}

void DSCaptureGraph::apply_audio_monitor_state() {
    if (!basic_audio_) {
        return;
    }

    const long volume = audio_monitor_enabled_ ? 0L : -10000L;
    const HRESULT hr = basic_audio_->put_Volume(volume);
    if (FAILED(hr)) {
        LOG_WARN("Failed to apply audio monitor volume: 0x{:08X}", hr);
    }
}

const captura::CaptureFormat& DSCaptureGraph::get_format() const {
    return format_;
}

const captura::DeviceInfo& DSCaptureGraph::get_device() const {
    return device_;
}

void DSCaptureGraph::cleanup() {
    LOG_DEBUG("Limpando recursos do grafo");
    
    // Stops capture if it is running
    if (is_running_) {
        stop();
    }
    
    // Releases the COM objects
    grabber_callback_.Reset();
    audio_grabber_callback_.Reset();
    audio_sample_grabber_.Reset();
    audio_sample_grabber_filter_.Reset();
    sample_grabber_.Reset();
    audio_renderer_.Reset();
    null_renderer_.Reset();
    sample_grabber_filter_.Reset();
    audio_source_filter_.Reset();
    source_filter_.Reset();
    media_control_.Reset();
    basic_audio_.Reset();
    capture_graph_builder_.Reset();
    graph_builder_.Reset();
}

} // namespace capture
