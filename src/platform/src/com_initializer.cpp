#include "platform/com_initializer.hpp"
#include "diagnostics/logger.hpp"
#include <stdexcept>

namespace captura {

COMInitializer::COMInitializer()
    : initialized_(false) {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    
    if (SUCCEEDED(hr)) {
        initialized_ = true;
        LOG_DEBUG("COM initialized successfully");
    } else if (hr == RPC_E_CHANGED_MODE) {
        // Already initialized in different mode, continue anyway
        initialized_ = true;
        LOG_WARN("COM already initialized in different threading mode");
    } else {
        LOG_ERROR("Failed to initialize COM: HRESULT {:#x}", static_cast<uint32_t>(hr));
        throw std::runtime_error("COM initialization failed");
    }
}

COMInitializer::~COMInitializer() {
    if (initialized_) {
        CoUninitialize();
        LOG_DEBUG("COM uninitialized");
    }
}

} // namespace captura
