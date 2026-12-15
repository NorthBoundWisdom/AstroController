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

if(UNIX AND NOT APPLE)
    set_target_properties(astro-surface astro-monitor astro-review PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
    )
endif()

if(NOT APPLE)
    install(TARGETS astro-surface astro-monitor astro-review
        RUNTIME DESTINATION bin
    )
endif()
