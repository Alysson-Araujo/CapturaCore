# Core library
add_library(captura_core STATIC
    src/device_manager.cpp
    src/capture_format.cpp
)

target_include_directories(captura_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_core
    PUBLIC
        captura_common
        captura_diagnostics
        captura_capture
)

target_compile_features(captura_core
    PUBLIC cxx_std_20
)
