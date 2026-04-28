# Diagnostics library
add_library(captura_diagnostics STATIC
    src/logger.cpp
)

target_include_directories(captura_diagnostics
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_diagnostics
    PUBLIC
        spdlog::spdlog
)

target_compile_features(captura_diagnostics
    PUBLIC cxx_std_20
)
