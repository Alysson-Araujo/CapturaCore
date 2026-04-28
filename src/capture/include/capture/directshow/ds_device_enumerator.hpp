#pragma once

#include "capture/idevice_enumerator.hpp"
#include <windows.h>
#include <dshow.h>
#include <wrl/client.h>
#include <vector>
#include <string>

// Link DirectShow libraries
#pragma comment(lib, "strmiids.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

namespace captura {

/**
 * @brief DirectShow implementation of device enumeration
 * 
 * Uses ICreateDevEnum to discover video capture devices compatible
 * with DirectShow (webcams, capture cards, virtual cameras)
 */
class DirectShowDeviceEnumerator : public IDeviceEnumerator {
public:
    DirectShowDeviceEnumerator();
    ~DirectShowDeviceEnumerator() override;
    
    Result<std::vector<DeviceInfo>, Error> enumerate() override;
    Result<std::vector<CaptureFormat>, Error> 
        getSupportedFormats(const std::string& devicePath) override;
    
private:
    // Helper methods
    Result<DeviceInfo, Error> createDeviceInfo(IMoniker* moniker);
    Result<std::vector<CaptureFormat>, Error> 
        enumerateFormats(IBaseFilter* sourceFilter);
    
    DeviceType inferDeviceType(const std::string& friendlyName);
    DeviceStatus checkDeviceStatus(IMoniker* moniker);
    
    // Convert GUID to string for pixel formats
    PixelFormat mediaSubtypeToPixelFormat(const GUID& subtype);
    std::string guidToString(const GUID& guid);
};

} // namespace captura
