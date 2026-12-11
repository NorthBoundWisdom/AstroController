add_library(ConsoleSurfaceHost STATIC
    include/AstroController/ConsoleSurfaceHost/DeviceAdapterInterface.h
    include/AstroController/ConsoleSurfaceHost/MCPStdioServer.h
    include/AstroController/ConsoleSurfaceHost/ReviewCLI.h
    include/AstroController/ConsoleSurfaceHost/MonitorCLI.h
    src/MCPStdioServer.cpp
    src/ReviewCLI.cpp
    src/MonitorCLI.cpp
)

add_library(Astro::ConsoleSurfaceHost ALIAS ConsoleSurfaceHost)

target_include_directories(ConsoleSurfaceHost
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(ConsoleSurfaceHost
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
)
