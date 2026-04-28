# UI library (Qt-based)
set(CMAKE_AUTOMOC ON)

add_library(captura_ui STATIC
    # Headers (needed for MOC)
    include/ui/main_window.hpp
    include/ui/device_list_widget.hpp
    include/ui/preview_widget.hpp
    include/ui/metrics_panel.hpp
    include/ui/settings_dialog.hpp
    
    # Sources
    src/main_window.cpp
    src/device_list_widget.cpp
    src/preview_widget.cpp
    src/metrics_panel.cpp
    src/settings_dialog.cpp
)

target_include_directories(captura_ui
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(captura_ui
    PUBLIC
        captura_core
        captura_config
        captura_diagnostics
        captura_pipeline
        captura_render
        captura_capture
        Qt6::Core
        Qt6::Widgets
        Qt6::Gui
)

target_compile_features(captura_ui
    PUBLIC cxx_std_20
)
