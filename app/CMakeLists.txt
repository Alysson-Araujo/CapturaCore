# CapturaCore executable
add_executable(CapturaCore
    main.cpp
)

target_link_libraries(CapturaCore
    PRIVATE
        captura_ui
        captura_core
        captura_common
        captura_config
        captura_diagnostics
        captura_platform
        Qt6::Core
        Qt6::Widgets
)

# Set subsystem to Windows (no console) for release builds
if(MSVC)
    set_target_properties(CapturaCore PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
    )
endif()

# Copy Qt DLLs on Windows
if(WIN32)
    set(QT_BIN_DIR "$<TARGET_FILE_DIR:Qt6::Core>")
    set(QT_PLATFORM_PLUGIN "${QT_BIN_DIR}/../plugins/platforms/qwindows$<$<CONFIG:Debug>:d>.dll")

    add_custom_command(TARGET CapturaCore POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:Qt6::Core>
        $<TARGET_FILE:Qt6::Gui>
        $<TARGET_FILE:Qt6::Widgets>
        $<TARGET_FILE_DIR:CapturaCore>
    )

    add_custom_command(TARGET CapturaCore POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:CapturaCore>/platforms"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${QT_PLATFORM_PLUGIN}"
        "$<TARGET_FILE_DIR:CapturaCore>/platforms/"
    )
endif()
