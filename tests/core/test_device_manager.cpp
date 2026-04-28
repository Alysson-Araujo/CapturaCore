#include <catch2/catch_test_macros.hpp>
#include "core/device_manager.hpp"

using namespace captura;

// Mock enumerator for testing (to be implemented)
/*
class MockDeviceEnumerator : public IDeviceEnumerator {
public:
    void addMockDevice(const DeviceInfo& device) {
        mockDevices_.push_back(device);
    }
    
    Result<std::vector<DeviceInfo>, Error> enumerate() override {
        return Result<std::vector<DeviceInfo>, Error>::ok(mockDevices_);
    }
    
private:
    std::vector<DeviceInfo> mockDevices_;
};
*/

TEST_CASE("DeviceManager basic operations", "[device_manager]") {
    SECTION("Construction") {
        // DeviceManager manager;
        // Test will be enabled when DirectShow backend is implemented
        REQUIRE(true);
    }
    
    // TODO: Add tests with mock enumerator
    // SECTION("Enumerate devices") {
    //     auto mockEnum = std::make_unique<MockDeviceEnumerator>();
    //     mockEnum->addMockDevice(DeviceInfo{
    //         .friendlyName = "Test Camera",
    //         .devicePath = "\\\\?\\test#vid_1234",
    //         .type = DeviceType::Webcam,
    //         .status = DeviceStatus::Available
    //     });
    //     
    //     DeviceManager manager(std::move(mockEnum));
    //     auto result = manager.enumerateDevices();
    //     
    //     REQUIRE(result.isOk());
    //     REQUIRE(result.value().size() == 1);
    //     REQUIRE(result.value()[0].friendlyName == "Test Camera");
    // }
}
