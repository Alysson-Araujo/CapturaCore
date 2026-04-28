#pragma once

#include "common/types.hpp"
#include "capture_format.hpp"
#include <string>
#include <vector>

namespace captura {

struct DeviceInfo {
    std::string friendlyName;          // User-friendly name
    std::string devicePath;            // Moniker string (unique identifier)
    std::string symbolicLink;          // Device symbolic link
    DeviceType type;                   // Camera, CaptureCard, Virtual
    DeviceStatus status;               // Available, InUse, Disconnected, Error
    
    // Capabilities
    std::vector<CaptureFormat> supportedFormats;
    
    // Metadata
    std::string manufacturer;
    std::string model;
    std::string driverVersion;
    
    // Comparison
    bool operator==(const DeviceInfo& other) const {
        return devicePath == other.devicePath;
    }
    
    bool operator!=(const DeviceInfo& other) const {
        return !(*this == other);
    }
};

} // namespace captura
