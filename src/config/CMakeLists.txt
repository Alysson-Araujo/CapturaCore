# Config library
add_library(captura_config STATIC
    src/settings_manager.cpp
)

target_include_directories(captura_config
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_config
    PUBLIC
        captura_common
        captura_diagnostics
        nlohmann_json::nlohmann_json
)

target_compile_features(captura_config
    PUBLIC cxx_std_20
)
