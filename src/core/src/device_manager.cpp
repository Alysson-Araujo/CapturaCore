#include "core/device_manager.hpp"
#include "capture/directshow/ds_device_enumerator.hpp"
#include "diagnostics/logger.hpp"

namespace captura {

// Pimpl implementation
class DeviceManager::Impl {
public:
    explicit Impl(std::unique_ptr<IDeviceEnumerator> enumerator)
        : enumerator_(std::move(enumerator)) {}
    
    std::unique_ptr<IDeviceEnumerator> enumerator_;
    std::vector<DeviceInfo> cachedDevices_;
};

DeviceManager::DeviceManager(std::unique_ptr<IDeviceEnumerator> enumerator)
    : impl_(std::make_unique<Impl>(std::move(enumerator))) {
    LOG_DEBUG("DeviceManager created with custom enumerator");
}

DeviceManager::DeviceManager()
    : impl_(std::make_unique<Impl>(std::make_unique<DirectShowDeviceEnumerator>())) {
    LOG_DEBUG("DeviceManager created with DirectShow enumerator");
}

DeviceManager::~DeviceManager() = default;

Result<std::vector<DeviceInfo>, Error> DeviceManager::enumerateDevices() {
    LOG_INFO("Enumerating capture devices...");
    
    if (!impl_->enumerator_) {
        return Result<std::vector<DeviceInfo>, Error>::err(
            Error{ErrorCategory::System, 0, "Enumerator not initialized"});
    }
    
    auto result = impl_->enumerator_->enumerate();
    
    if (result.isOk()) {
        impl_->cachedDevices_ = result.value();
        LOG_INFO("Found {} capture devices", impl_->cachedDevices_.size());
    } else {
        LOG_ERROR("Device enumeration failed: {}", result.error().message);
    }
    
    return result;
}

Result<DeviceInfo, Error> DeviceManager::getDeviceInfo(const std::string& devicePath) {
    LOG_DEBUG("Getting info for device: {}", devicePath);
    
    // Search in cached devices
    for (const auto& device : impl_->cachedDevices_) {
        if (device.devicePath == devicePath) {
            return Result<DeviceInfo, Error>::ok(device);
        }
    }
    
    return Result<DeviceInfo, Error>::err(
        Error{ErrorCategory::Device, 0, "Device not found: " + devicePath});
}

Result<std::vector<CaptureFormat>, Error> DeviceManager::getSupportedFormats(
    const std::string& devicePath) {
    LOG_DEBUG("Getting supported formats for device: {}", devicePath);
    
    if (!impl_->enumerator_) {
        return Result<std::vector<CaptureFormat>, Error>::err(
            Error{ErrorCategory::System, 0, "Enumerator not initialized"});
    }
    
    return impl_->enumerator_->getSupportedFormats(devicePath);
}

bool DeviceManager::isDeviceAvailable(const std::string& devicePath) {
    auto result = getDeviceInfo(devicePath);
    if (result.isErr()) {
        return false;
    }
    
    return result.value().status == DeviceStatus::Available;
}

} // namespace captura
