# Pipeline library
add_library(captura_pipeline STATIC
    include/pipeline/frame.hpp
    include/pipeline/frame_queue.hpp
    src/frame_queue.cpp
)

target_include_directories(captura_pipeline
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_pipeline
    PUBLIC
        captura_core
        captura_common
        captura_diagnostics
)

target_compile_features(captura_pipeline
    PUBLIC cxx_std_20
)
