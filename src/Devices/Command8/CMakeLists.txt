add_library(Command8 STATIC
    include/AstroController/Devices/Command8/Command8Protocol.h
    include/AstroController/Devices/Command8/Command8Safety.h
    include/AstroController/Devices/Command8/Command8Device.h
    include/AstroController/Devices/Command8/Command8NativeSession.h
    src/Command8Protocol.cpp
    src/Command8Safety.cpp
    src/Command8Device.cpp
    src/Command8NativeSession.cpp
)

add_library(Astro::Command8 ALIAS Command8)

target_include_directories(Command8
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(Command8
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
)
