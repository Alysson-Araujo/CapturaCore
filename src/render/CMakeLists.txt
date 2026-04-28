# Render library (Direct3D 11)
add_library(captura_render STATIC
    include/render/irenderer.hpp
    include/render/d3d11_renderer.hpp
    src/d3d11_renderer.cpp
)

target_include_directories(captura_render
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_render
    PUBLIC
        captura_core
        captura_common
        captura_diagnostics
        captura_pipeline
        # D3D11 libs
        d3d11
        dxgi
        d3dcompiler
)

target_compile_features(captura_render
    PUBLIC cxx_std_20
)
