add_library(FaderPort STATIC
    include/AstroController/Devices/FaderPort/FaderPortProtocol.h
    include/AstroController/Devices/FaderPort/FaderPortSafety.h
    include/AstroController/Devices/FaderPort/FaderPortDevice.h
    include/AstroController/Devices/FaderPort/FaderPortNativeSession.h
    src/FaderPortProtocol.cpp
    src/FaderPortSafety.cpp
    src/FaderPortDevice.cpp
    src/FaderPortNativeSession.cpp
)

add_library(Astro::FaderPort ALIAS FaderPort)

target_include_directories(FaderPort
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(FaderPort
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
)
