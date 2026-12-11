add_library(XTouchOne STATIC
    include/AstroController/Devices/XTouchOne/XTouchOneProtocol.h
    include/AstroController/Devices/XTouchOne/XTouchOneSafety.h
    include/AstroController/Devices/XTouchOne/XTouchOneDevice.h
    include/AstroController/Devices/XTouchOne/XTouchOneNativeSession.h
    src/XTouchOneProtocol.cpp
    src/XTouchOneSafety.cpp
    src/XTouchOneDevice.cpp
    src/XTouchOneNativeSession.cpp
)

add_library(Astro::XTouchOne ALIAS XTouchOne)

target_include_directories(XTouchOne
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(XTouchOne
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleCapture
        Astro::ConsoleMIDI
        Astro::ConsoleWorkspace
)
