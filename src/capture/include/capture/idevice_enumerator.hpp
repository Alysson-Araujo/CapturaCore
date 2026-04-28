#pragma once

#include "core/device_info.hpp"
#include "common/result.hpp"
#include <vector>

namespace captura {

/**
 * @brief Interface for device enumeration backends
 * 
 * Allows different implementations (DirectShow, Media Foundation, etc.)
 */
class IDeviceEnumerator {
public:
    virtual ~IDeviceEnumerator() = default;
    
    /**
     * @brief Enumerate all available video capture devices
     * @return Result containing vector of DeviceInfo or Error
     */
    virtual Result<std::vector<DeviceInfo>, Error> enumerate() = 0;
    
    /**
     * @brief Get supported capture formats for a specific device
     * @param devicePath Unique device identifier (moniker string)
     * @return Result containing vector of CaptureFormat or Error
     */
    virtual Result<std::vector<CaptureFormat>, Error> 
        getSupportedFormats(const std::string& devicePath) = 0;
};

} // namespace captura
