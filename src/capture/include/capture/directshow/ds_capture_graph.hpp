#pragma once

#include "capture/icapture_graph.hpp"
#include "capture/directshow/qedit_compat.hpp"
#include "common/result.hpp"
#include "common/error.hpp"
#include "core/device_info.hpp"
#include "core/capture_format.hpp"
#include "pipeline/frame.hpp"
#include <dshow.h>
#include <wrl/client.h>
#include <atomic>

using Microsoft::WRL::ComPtr;
using captura::Result;
using captura::Error;
using captura::ErrorCategory;

namespace capture {

/**
 * @brief SampleGrabber callback used to receive DirectShow frames
 */
class SampleGrabberCallback : public ISampleGrabberCB {
public:
    explicit SampleGrabberCallback(FrameCallback callback);
    virtual ~SampleGrabberCallback() = default;

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    // ISampleGrabberCB
    STDMETHODIMP SampleCB(double time, IMediaSample* sample) override;
    STDMETHODIMP BufferCB(double time, BYTE* buffer, long length) override;

    void set_format(uint32_t width, uint32_t height, uint32_t stride, uint32_t pixel_format);

private:
    std::atomic<ULONG> ref_count_{1};
    FrameCallback frame_callback_;
    std::atomic<uint64_t> frame_number_{0};
    
    // Frame format
    uint32_t width_{0};
    uint32_t height_{0};
    uint32_t stride_{0};
    uint32_t pixel_format_{0};
};

/**
 * @brief SampleGrabber callback used to receive DirectShow audio samples
 */
class AudioSampleGrabberCallback : public ISampleGrabberCB {
public:
    explicit AudioSampleGrabberCallback(AudioSampleCallback callback);
    virtual ~AudioSampleGrabberCallback() = default;

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    // ISampleGrabberCB
    STDMETHODIMP SampleCB(double time, IMediaSample* sample) override;
    STDMETHODIMP BufferCB(double time, BYTE* buffer, long length) override;

    void set_format(uint32_t sample_rate, uint16_t channels, uint16_t bits_per_sample);

private:
    std::atomic<ULONG> ref_count_{1};
    AudioSampleCallback audio_callback_;
    uint32_t sample_rate_{0};
    uint16_t channels_{0};
    uint16_t bits_per_sample_{0};
};

/**
 * @brief DirectShow implementation of the capture graph
 */
class DSCaptureGraph : public ICaptureGraph {
public:
    DSCaptureGraph();
    ~DSCaptureGraph() override;

    Result<void> build(const captura::DeviceInfo& device, 
                      const captura::CaptureFormat& format) override;
    Result<void> start() override;
    Result<void> stop() override;
    
    [[nodiscard]] bool is_running() const override;
    void set_frame_callback(FrameCallback callback) override;
    void set_audio_callback(AudioSampleCallback callback) override;
    void set_audio_monitor_enabled(bool enabled);
    [[nodiscard]] bool audio_monitor_enabled() const;
    [[nodiscard]] const captura::CaptureFormat& get_format() const override;
    [[nodiscard]] const captura::DeviceInfo& get_device() const override;

private:
    // Builds the capture graph
    Result<void> build_graph();
    
    // Applies the desired format to the source filter before connecting
    Result<void> apply_format_to_source();
    
    // Configures the capture format on the device
    Result<void> configure_format();

    // Configures the audio format negotiated by the audio sample grabber
    Result<void> configure_audio_format();

    // Tries to find an external audio input filter matching the selected video device
    ComPtr<IBaseFilter> try_find_matching_audio_source_filter();
    
    // Releases all graph resources
    void cleanup();

    // Applies audio monitor volume state when available
    void apply_audio_monitor_state();

    // Device and format information
    captura::DeviceInfo device_;
    captura::CaptureFormat format_;
    
    // DirectShow COM objects
    ComPtr<IGraphBuilder> graph_builder_;
    ComPtr<ICaptureGraphBuilder2> capture_graph_builder_;
    ComPtr<IMediaControl> media_control_;
    ComPtr<IBasicAudio> basic_audio_;
    ComPtr<IBaseFilter> source_filter_;
    ComPtr<IBaseFilter> audio_source_filter_;
    ComPtr<IBaseFilter> sample_grabber_filter_;
    ComPtr<IBaseFilter> audio_sample_grabber_filter_;
    ComPtr<IBaseFilter> null_renderer_;
    ComPtr<IBaseFilter> audio_renderer_;
    ComPtr<ISampleGrabber> sample_grabber_;
    ComPtr<ISampleGrabber> audio_sample_grabber_;
    
    // Callback used to receive frames
    ComPtr<SampleGrabberCallback> grabber_callback_;
    ComPtr<AudioSampleGrabberCallback> audio_grabber_callback_;
    FrameCallback frame_callback_;
    AudioSampleCallback audio_callback_;

    std::atomic<bool> is_running_{false};
    std::atomic<bool> audio_monitor_enabled_{true};
};

} // namespace capture
