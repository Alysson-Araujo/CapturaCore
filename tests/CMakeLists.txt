# Tests
if(BUILD_TESTS)
    add_executable(captura_tests
        core/test_capture_format.cpp
        core/test_device_manager.cpp
        common/test_result.cpp
    )
    
    target_link_libraries(captura_tests
        PRIVATE
            captura_core
            captura_common
            Catch2::Catch2WithMain
    )
    
    # Discover tests
    include(CTest)
    include(Catch)
    catch_discover_tests(captura_tests)
endif()
