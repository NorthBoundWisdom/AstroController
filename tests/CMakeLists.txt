function(astro_add_qt_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

if(TARGET Astro::SurfacePlugins AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test_surface_plugins.cpp")
    astro_add_qt_test(test_surface_plugins test_surface_plugins.cpp Astro::SurfacePlugins)
endif()

if(TARGET Astro::ControlSurfaceKit AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test_control_surface_kit.cpp")
    astro_add_qt_test(test_control_surface_kit test_control_surface_kit.cpp Astro::ControlSurfaceKit)
endif()

if(TARGET Astro::ConsoleMIDI AND TARGET Astro::ConsoleCapture AND TARGET Astro::ConsoleWorkspace
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test_console_midi_capture.cpp")
    astro_add_qt_test(test_console_midi_capture test_console_midi_capture.cpp
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
    )
endif()

if(TARGET Astro::ConsoleSurfaceHost AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test_console_workspace_host.cpp")
    astro_add_qt_test(test_console_workspace_host test_console_workspace_host.cpp
        Astro::ConsoleSurfaceHost
        Astro::ConsoleWorkspace
        Astro::SurfacePlugins
    )
endif()

if(TARGET Astro::FaderPort AND TARGET Astro::XTouchOne AND TARGET Astro::XTouchCompact AND TARGET Astro::BCR2000 AND TARGET Astro::Command8 AND TARGET Astro::MiraboxM18
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/test_devices.cpp")
    astro_add_qt_test(test_devices test_devices.cpp
        Astro::FaderPort
        Astro::XTouchOne
        Astro::XTouchCompact
        Astro::BCR2000
        Astro::Command8
        Astro::MiraboxM18
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::SurfacePlugins
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/qt_ui/CMakeLists.txt")
    add_subdirectory(qt_ui)
endif()

if(TARGET Astro::ConsoleUI)
    astro_add_qt_test(test_mock_controller test_mock_controller.cpp Astro::ConsoleUI)
    set_tests_properties(test_mock_controller PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
