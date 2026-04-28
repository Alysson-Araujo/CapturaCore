# Platform library (Windows-specific code)
add_library(captura_platform STATIC
    src/com_initializer.cpp
)

target_include_directories(captura_platform
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_platform
    PUBLIC
        captura_common
        captura_diagnostics
        ole32
)

target_compile_features(captura_platform
    PUBLIC cxx_std_20
)
