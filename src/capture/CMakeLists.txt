# Capture library (DirectShow backend)
add_library(captura_capture STATIC
    include/capture/idevice_enumerator.hpp
    include/capture/icapture_graph.hpp
    include/capture/directshow/ds_device_enumerator.hpp
    include/capture/directshow/ds_capture_graph.hpp
    include/capture/directshow/qedit_compat.hpp
    src/directshow/ds_device_enumerator.cpp
    src/directshow/ds_capture_graph.cpp
)

target_include_directories(captura_capture
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_capture
    PUBLIC
        captura_core
        captura_common
        captura_diagnostics
        captura_pipeline
        # DirectShow libs
        strmiids
        ole32
        oleaut32
)

# Add Windows-specific definitions
target_compile_definitions(captura_capture
    PRIVATE
        _WIN32_DCOM
)

target_compile_features(captura_capture
    PUBLIC cxx_std_20
)
