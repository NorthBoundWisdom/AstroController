add_library(XTouchCompact STATIC
    include/AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h
    include/AstroController/Devices/XTouchCompact/XTouchCompactSafety.h
    include/AstroController/Devices/XTouchCompact/XTouchCompactDevice.h
    src/XTouchCompactProtocol.cpp
    src/XTouchCompactSafety.cpp
    src/XTouchCompactDevice.cpp
)

add_library(Astro::XTouchCompact ALIAS XTouchCompact)

target_include_directories(XTouchCompact
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(XTouchCompact
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleMIDI
        Astro::ConsoleCapture
        Astro::ConsoleWorkspace
)
