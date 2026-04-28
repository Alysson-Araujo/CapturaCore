#include <catch2/catch_test_macros.hpp>
#include "core/capture_format.hpp"

using namespace captura;

TEST_CASE("CaptureFormat construction", "[capture_format]") {
    SECTION("Default constructor") {
        CaptureFormat format;
        
        REQUIRE(format.width == 0);
        REQUIRE(format.height == 0);
        REQUIRE(format.frameRate == 0.0);
        REQUIRE(format.pixelFormat == PixelFormat::Unknown);
    }
    
    SECTION("Parameterized constructor") {
        CaptureFormat format(1920, 1080, 60.0, PixelFormat::YUY2);
        
        REQUIRE(format.width == 1920);
        REQUIRE(format.height == 1080);
        REQUIRE(format.frameRate == 60.0);
        REQUIRE(format.pixelFormat == PixelFormat::YUY2);
    }
}

TEST_CASE("CaptureFormat calculations", "[capture_format]") {
    SECTION("YUY2 size calculation") {
        uint32_t size = CaptureFormat::calculateSize(1920, 1080, PixelFormat::YUY2);
        REQUIRE(size == 1920 * 1080 * 2);  // 4:2:2 format
    }
    
    SECTION("RGB24 size calculation") {
        uint32_t size = CaptureFormat::calculateSize(1920, 1080, PixelFormat::RGB24);
        REQUIRE(size == 1920 * 1080 * 3);
    }
    
    SECTION("NV12 size calculation") {
        uint32_t size = CaptureFormat::calculateSize(1920, 1080, PixelFormat::NV12);
        REQUIRE(size == 1920 * 1080 * 3 / 2);  // 4:2:0 format
    }
}

TEST_CASE("CaptureFormat comparison", "[capture_format]") {
    CaptureFormat format1(1920, 1080, 60.0, PixelFormat::YUY2);
    CaptureFormat format2(1920, 1080, 60.0, PixelFormat::YUY2);
    CaptureFormat format3(1280, 720, 30.0, PixelFormat::NV12);
    
    SECTION("Equality") {
        REQUIRE(format1 == format2);
    }
    
    SECTION("Inequality") {
        REQUIRE(format1 != format3);
    }
}

TEST_CASE("CaptureFormat toString", "[capture_format]") {
    CaptureFormat format(1920, 1080, 59.94, PixelFormat::YUY2);
    
    std::string str = format.toString();
    
    REQUIRE(str.find("1920x1080") != std::string::npos);
    REQUIRE(str.find("59.94") != std::string::npos);
    REQUIRE(str.find("YUY2") != std::string::npos);
}
