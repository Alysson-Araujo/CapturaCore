# Common utilities library
add_library(captura_common STATIC
    src/error.cpp
)

target_include_directories(captura_common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_common
    PUBLIC
        spdlog::spdlog
)

target_compile_features(captura_common
    PUBLIC cxx_std_20
)
