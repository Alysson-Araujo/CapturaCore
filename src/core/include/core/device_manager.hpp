#pragma once

#include "device_info.hpp"
#include "common/result.hpp"
#include <vector>
#include <memory>

namespace captura {

// Forward declarations
class IDeviceEnumerator;

class DeviceManager {
public:
    explicit DeviceManager(std::unique_ptr<IDeviceEnumerator> enumerator);
    DeviceManager();  // Uses default DirectShow enumerator
    ~DeviceManager();
    
    // Device discovery
    Result<std::vector<DeviceInfo>, Error> enumerateDevices();
    Result<DeviceInfo, Error> getDeviceInfo(const std::string& devicePath);
    
    // Capabilities
    Result<std::vector<CaptureFormat>, Error> getSupportedFormats(const std::string& devicePath);
    
    // Status
    bool isDeviceAvailable(const std::string& devicePath);
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace captura
