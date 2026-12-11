add_library(BCR2000 STATIC
    include/AstroController/Devices/BCR2000/BCR2000Protocol.h
    include/AstroController/Devices/BCR2000/BCR2000Safety.h
    include/AstroController/Devices/BCR2000/BCR2000Device.h
    src/BCR2000Protocol.cpp
    src/BCR2000Safety.cpp
    src/BCR2000Device.cpp
)

add_library(Astro::BCR2000 ALIAS BCR2000)

target_include_directories(BCR2000
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(BCR2000
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
)
