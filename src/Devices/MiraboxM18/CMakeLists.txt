add_library(MiraboxM18 STATIC
    include/AstroController/Devices/MiraboxM18/MiraboxM18Protocol.h
    include/AstroController/Devices/MiraboxM18/MiraboxM18Device.h
    include/AstroController/Devices/MiraboxM18/MiraboxM18HidTransport.h
    src/MiraboxM18Protocol.cpp
    src/MiraboxM18Device.cpp
    src/MiraboxM18HidTransport.cpp
)

add_library(Astro::MiraboxM18 ALIAS MiraboxM18)

target_include_directories(MiraboxM18
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(MiraboxM18
    PUBLIC
        Qt6::Core
        Astro::SurfacePlugins
        Astro::ControlSurfaceKit
        Astro::ConsoleWorkspace
)

if(APPLE)
    target_link_libraries(MiraboxM18 PRIVATE "-framework IOKit" "-framework CoreFoundation")
endif()
