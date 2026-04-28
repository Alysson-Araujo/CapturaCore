#include "capture/directshow/ds_device_enumerator.hpp"
#include "diagnostics/logger.hpp"
#include <comdef.h>
#include <strmif.h>
#include <dvdmedia.h>
#include <algorithm>
#include <cctype>

using Microsoft::WRL::ComPtr;

namespace captura {

DirectShowDeviceEnumerator::DirectShowDeviceEnumerator() {
    LOG_DEBUG("DirectShowDeviceEnumerator created");
}

DirectShowDeviceEnumerator::~DirectShowDeviceEnumerator() {
    LOG_DEBUG("DirectShowDeviceEnumerator destroyed");
}

Result<std::vector<DeviceInfo>, Error> DirectShowDeviceEnumerator::enumerate() {
    LOG_INFO("Enumerating DirectShow video capture devices...");
    
    std::vector<DeviceInfo> devices;
    
    // Create system device enumerator
    ComPtr<ICreateDevEnum> devEnum;
    HRESULT hr = CoCreateInstance(CLSID_SystemDeviceEnum, nullptr, 
                                   CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&devEnum));
    
    if (FAILED(hr)) {
        LOG_ERROR("Failed to create ICreateDevEnum: HRESULT {:#x}", static_cast<uint32_t>(hr));
        return Result<std::vector<DeviceInfo>, Error>::err(
            Error{ErrorCategory::System, static_cast<int>(hr), 
                  "Failed to create device enumerator"});
    }
    
    // Enumerate video input devices
    ComPtr<IEnumMoniker> enumMoniker;
    hr = devEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &enumMoniker, 0);
    
    if (hr == S_FALSE || !enumMoniker) {
        LOG_WARN("No video capture devices found");
        return Result<std::vector<DeviceInfo>, Error>::ok(devices);
    }
    
    if (FAILED(hr)) {
        LOG_ERROR("Failed to enumerate devices: HRESULT {:#x}", static_cast<uint32_t>(hr));
        return Result<std::vector<DeviceInfo>, Error>::err(
            Error{ErrorCategory::Device, static_cast<int>(hr), 
                  "Failed to enumerate video devices"});
    }
    
    // Iterate through devices
    ComPtr<IMoniker> moniker;
    while (enumMoniker->Next(1, &moniker, nullptr) == S_OK) {
        auto deviceResult = createDeviceInfo(moniker.Get());
        
        if (deviceResult.isOk()) {
            devices.push_back(deviceResult.value());
            LOG_INFO("Found device: {}", deviceResult.value().friendlyName);
        } else {
            LOG_WARN("Failed to get device info: {}", deviceResult.error().message);
        }
        
        moniker.Reset();
    }
    
    LOG_INFO("Device enumeration complete, found {} devices", devices.size());
    return Result<std::vector<DeviceInfo>, Error>::ok(std::move(devices));
}

Result<DeviceInfo, Error> DirectShowDeviceEnumerator::createDeviceInfo(IMoniker* moniker) {
    DeviceInfo info;
    
    // Get property bag
    ComPtr<IPropertyBag> propertyBag;
    HRESULT hr = moniker->BindToStorage(nullptr, nullptr, 
                                        IID_PPV_ARGS(&propertyBag));
    
    if (FAILED(hr)) {
        return Result<DeviceInfo, Error>::err(
            Error{ErrorCategory::Device, static_cast<int>(hr), 
                  "Failed to bind to device storage"});
    }
    
    // Get friendly name
    VARIANT varName;
    VariantInit(&varName);
    hr = propertyBag->Read(L"FriendlyName", &varName, nullptr);
    
    if (SUCCEEDED(hr)) {
        info.friendlyName = _com_util::ConvertBSTRToString(varName.bstrVal);
        VariantClear(&varName);
    } else {
        info.friendlyName = "Unknown Device";
    }
    
    // Get device path (moniker string)
    LPOLESTR oleStr = nullptr;
    hr = moniker->GetDisplayName(nullptr, nullptr, &oleStr);
    
    if (SUCCEEDED(hr)) {
        info.devicePath = _com_util::ConvertBSTRToString(oleStr);
        CoTaskMemFree(oleStr);
    }
    
    // Get device description (optional)
    VARIANT varDesc;
    VariantInit(&varDesc);
    hr = propertyBag->Read(L"Description", &varDesc, nullptr);
    
    if (SUCCEEDED(hr)) {
        info.manufacturer = _com_util::ConvertBSTRToString(varDesc.bstrVal);
        VariantClear(&varDesc);
    }
    
    // Infer device type from name
    info.type = inferDeviceType(info.friendlyName);
    
    // Check device status
    info.status = checkDeviceStatus(moniker);
    
    // Get supported formats
    ComPtr<IBaseFilter> sourceFilter;
    hr = moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(&sourceFilter));
    
    if (SUCCEEDED(hr)) {
        auto formatsResult = enumerateFormats(sourceFilter.Get());
        if (formatsResult.isOk()) {
            info.supportedFormats = formatsResult.value();
            LOG_DEBUG("Device '{}' supports {} formats", 
                      info.friendlyName, info.supportedFormats.size());
        }
    }
    
    return Result<DeviceInfo, Error>::ok(info);
}

Result<std::vector<CaptureFormat>, Error> 
DirectShowDeviceEnumerator::getSupportedFormats(const std::string& devicePath) {
    LOG_DEBUG("Getting supported formats for device: {}", devicePath);
    
    // Create bind context
    ComPtr<IBindCtx> bindCtx;
    HRESULT hr = CreateBindCtx(0, &bindCtx);
    if (FAILED(hr)) {
        return Result<std::vector<CaptureFormat>, Error>::err(
            Error{ErrorCategory::System, static_cast<int>(hr), 
                  "Failed to create bind context"});
    }
    
    // Parse moniker string
    std::wstring widePath(devicePath.begin(), devicePath.end());
    ComPtr<IMoniker> moniker;
    ULONG eaten;
    hr = MkParseDisplayName(bindCtx.Get(), widePath.c_str(), &eaten, &moniker);
    
    if (FAILED(hr)) {
        return Result<std::vector<CaptureFormat>, Error>::err(
            Error{ErrorCategory::Device, static_cast<int>(hr), 
                  "Failed to parse device path"});
    }
    
    // Bind to filter
    ComPtr<IBaseFilter> sourceFilter;
    hr = moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(&sourceFilter));
    
    if (FAILED(hr)) {
        return Result<std::vector<CaptureFormat>, Error>::err(
            Error{ErrorCategory::Device, static_cast<int>(hr), 
                  "Failed to bind to device filter"});
    }
    
    return enumerateFormats(sourceFilter.Get());
}

Result<std::vector<CaptureFormat>, Error> 
DirectShowDeviceEnumerator::enumerateFormats(IBaseFilter* sourceFilter) {
    std::vector<CaptureFormat> formats;
    
    // Find output pin
    ComPtr<IEnumPins> enumPins;
    HRESULT hr = sourceFilter->EnumPins(&enumPins);
    if (FAILED(hr)) {
        return Result<std::vector<CaptureFormat>, Error>::err(
            Error{ErrorCategory::Device, static_cast<int>(hr), 
                  "Failed to enumerate pins"});
    }
    
    ComPtr<IPin> pin;
    while (enumPins->Next(1, &pin, nullptr) == S_OK) {
        PIN_DIRECTION pinDir;
        pin->QueryDirection(&pinDir);
        
        if (pinDir == PINDIR_OUTPUT) {
            // Get stream config interface
            ComPtr<IAMStreamConfig> streamConfig;
            hr = pin->QueryInterface(IID_PPV_ARGS(&streamConfig));
            
            if (SUCCEEDED(hr)) {
                int count, size;
                hr = streamConfig->GetNumberOfCapabilities(&count, &size);
                
                if (SUCCEEDED(hr)) {
                    LOG_DEBUG("Found {} capabilities on pin", count);
                    
                    for (int i = 0; i < count; i++) {
                        AM_MEDIA_TYPE* mediaType;
                        VIDEO_STREAM_CONFIG_CAPS caps;
                        
                        hr = streamConfig->GetStreamCaps(i, &mediaType, 
                                                          reinterpret_cast<BYTE*>(&caps));
                        
                        if (SUCCEEDED(hr)) {
                            // Check if video format
                            if (mediaType->formattype == FORMAT_VideoInfo) {
                                VIDEOINFOHEADER* vih = 
                                    reinterpret_cast<VIDEOINFOHEADER*>(mediaType->pbFormat);
                                
                                CaptureFormat format;
                                format.width = vih->bmiHeader.biWidth;
                                format.height = abs(vih->bmiHeader.biHeight);
                                format.frameRate = 10000000.0 / vih->AvgTimePerFrame;
                                format.pixelFormat = mediaSubtypeToPixelFormat(mediaType->subtype);
                                format.stride = CaptureFormat::calculateStride(
                                    format.width, format.pixelFormat);
                                format.sizeBytes = CaptureFormat::calculateSize(
                                    format.width, format.height, format.pixelFormat);
                                
                                // Avoid duplicates
                                bool isDuplicate = false;
                                for (const auto& existing : formats) {
                                    if (existing == format) {
                                        isDuplicate = true;
                                        break;
                                    }
                                }
                                
                                if (!isDuplicate && format.pixelFormat != PixelFormat::Unknown) {
                                    formats.push_back(format);
                                    LOG_DEBUG("Format: {}", format.toString());
                                }
                            } else if (mediaType->formattype == FORMAT_VideoInfo2) {
                                VIDEOINFOHEADER2* vih2 = 
                                    reinterpret_cast<VIDEOINFOHEADER2*>(mediaType->pbFormat);
                                
                                CaptureFormat format;
                                format.width = vih2->bmiHeader.biWidth;
                                format.height = abs(vih2->bmiHeader.biHeight);
                                format.frameRate = 10000000.0 / vih2->AvgTimePerFrame;
                                format.pixelFormat = mediaSubtypeToPixelFormat(mediaType->subtype);
                                format.stride = CaptureFormat::calculateStride(
                                    format.width, format.pixelFormat);
                                format.sizeBytes = CaptureFormat::calculateSize(
                                    format.width, format.height, format.pixelFormat);
                                
                                bool isDuplicate = false;
                                for (const auto& existing : formats) {
                                    if (existing == format) {
                                        isDuplicate = true;
                                        break;
                                    }
                                }
                                
                                if (!isDuplicate && format.pixelFormat != PixelFormat::Unknown) {
                                    formats.push_back(format);
                                    LOG_DEBUG("Format: {}", format.toString());
                                }
                            }
                            
                            // Free media type
                            if (mediaType->cbFormat != 0) {
                                CoTaskMemFree(mediaType->pbFormat);
                            }
                            if (mediaType->pUnk != nullptr) {
                                mediaType->pUnk->Release();
                            }
                            CoTaskMemFree(mediaType);
                        }
                    }
                }
            }
        }
        
        pin.Reset();
    }
    
    LOG_INFO("Enumerated {} unique formats", formats.size());
    return Result<std::vector<CaptureFormat>, Error>::ok(std::move(formats));
}

DeviceType DirectShowDeviceEnumerator::inferDeviceType(const std::string& friendlyName) {
    std::string lowerName = friendlyName;
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    
    if (lowerName.find("virtual") != std::string::npos ||
        lowerName.find("obs") != std::string::npos ||
        lowerName.find("snap") != std::string::npos) {
        return DeviceType::VirtualCamera;
    }
    
    if (lowerName.find("elgato") != std::string::npos ||
        lowerName.find("avermedia") != std::string::npos ||
        lowerName.find("capture") != std::string::npos ||
        lowerName.find("hdmi") != std::string::npos) {
        return DeviceType::CaptureCard;
    }
    
    return DeviceType::Webcam;
}

DeviceStatus DirectShowDeviceEnumerator::checkDeviceStatus(IMoniker* moniker) {
    // Try to bind to the device
    ComPtr<IBaseFilter> filter;
    HRESULT hr = moniker->BindToObject(nullptr, nullptr, IID_PPV_ARGS(&filter));
    
    if (FAILED(hr)) {
        if (hr == VFW_E_CANNOT_CONNECT || hr == E_FAIL) {
            return DeviceStatus::Disconnected;
        }
        return DeviceStatus::Error;
    }
    
    return DeviceStatus::Available;
}

PixelFormat DirectShowDeviceEnumerator::mediaSubtypeToPixelFormat(const GUID& subtype) {
    if (subtype == MEDIASUBTYPE_YUY2) return PixelFormat::YUY2;
    if (subtype == MEDIASUBTYPE_NV12) return PixelFormat::NV12;
    if (subtype == MEDIASUBTYPE_RGB24) return PixelFormat::RGB24;
    if (subtype == MEDIASUBTYPE_RGB32) return PixelFormat::RGB32;
    if (subtype == MEDIASUBTYPE_MJPG) return PixelFormat::MJPEG;
    if (subtype == MEDIASUBTYPE_UYVY) return PixelFormat::UYVY;
    // Note: MEDIASUBTYPE_I420 not defined in standard DirectShow
    
    // Log unknown format for debugging
    LOG_DEBUG("Unknown media subtype: {}", guidToString(subtype));
    return PixelFormat::Unknown;
}

std::string DirectShowDeviceEnumerator::guidToString(const GUID& guid) {
    wchar_t guidStr[40];
    StringFromGUID2(guid, guidStr, 40);
    return _com_util::ConvertBSTRToString(guidStr);
}

} // namespace captura
