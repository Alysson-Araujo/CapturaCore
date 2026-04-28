#pragma once

#include <windows.h>
#include <combaseapi.h>

namespace captura {

class COMInitializer {
public:
    COMInitializer();
    ~COMInitializer();
    
    // Non-copyable, non-movable
    COMInitializer(const COMInitializer&) = delete;
    COMInitializer& operator=(const COMInitializer&) = delete;
    COMInitializer(COMInitializer&&) = delete;
    COMInitializer& operator=(COMInitializer&&) = delete;
    
    bool isInitialized() const { return initialized_; }
    
private:
    bool initialized_;
};

} // namespace captura
