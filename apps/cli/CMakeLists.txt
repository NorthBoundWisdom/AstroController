add_library(AstroDeviceRegistry STATIC
    DeviceAdapterRegistry.h
    DeviceAdapterRegistry.cpp
)

add_library(Astro::DeviceRegistry ALIAS AstroDeviceRegistry)

target_include_directories(AstroDeviceRegistry
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(AstroDeviceRegistry
    PUBLIC
        Qt6::Core
        Astro::ConsoleSurfaceHost
        Astro::FaderPort
        Astro::XTouchOne
        Astro::XTouchCompact
        Astro::BCR2000
        Astro::Command8
)

add_executable(astro-surface
    astro_surface_main.cpp
)
target_link_libraries(astro-surface
    PRIVATE
        Astro::DeviceRegistry
)

add_executable(astro-monitor
    astro_monitor_main.cpp
)
target_link_libraries(astro-monitor
    PRIVATE
        Astro::DeviceRegistry
)

add_executable(astro-review
    astro_review_main.cpp
)
target_link_libraries(astro-review
    PRIVATE
        Qt6::Core
        Astro::ConsoleSurfaceHost
)

add_executable(astro-mock astro_mock_main.cpp MockSelfTest.cpp)
target_link_libraries(astro-mock PRIVATE Astro::ConsoleUI)

if(UNIX AND NOT APPLE)
    set_target_properties(astro-surface astro-monitor astro-review astro-mock PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
    )
endif()

if(APPLE)
    set_target_properties(astro-mock PROPERTIES
        BUILD_RPATH "@executable_path/AstroControllerQt.app/Contents/Frameworks"
        INSTALL_RPATH "@executable_path/../Frameworks"
    )
    install(TARGETS astro-mock RUNTIME DESTINATION AstroControllerQt.app/Contents/MacOS)
else()
    install(TARGETS astro-surface astro-monitor astro-review astro-mock
        RUNTIME DESTINATION bin
    )
endif()
