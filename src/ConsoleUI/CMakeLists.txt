add_library(ConsoleUI STATIC
    include/AstroController/ConsoleUI/GeoControlsSetup.h
    include/AstroController/ConsoleUI/ConsoleAppController.h
    include/AstroController/ConsoleUI/MiraboxKeyRenderer.h
    src/GeoControlsSetup.cpp
    src/ConsoleAppController.cpp
    src/MockDeviceManager.cpp
    src/MockFeedback.cpp
    src/MiraboxKeyRenderer.cpp
)

add_library(Astro::ConsoleUI ALIAS ConsoleUI)

set_target_properties(ConsoleUI PROPERTIES
    AUTOMOC ON
    AUTORCC ON
)

target_include_directories(ConsoleUI
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(ConsoleUI
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        GeoControls::Controls
        GeoControls::AppShell
        Astro::FaderPort
        Astro::XTouchOne
        Astro::XTouchCompact
        Astro::BCR2000
        Astro::Command8
        Astro::MiraboxM18
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
        Astro::ControlSurfaceKit
        Astro::SurfacePlugins
)
