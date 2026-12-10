add_library(ControlSurfaceKit STATIC
    include/AstroController/ControlSurfaceKit/DeviceContracts.h
    include/AstroController/ControlSurfaceKit/BindingContext.h
    include/AstroController/ControlSurfaceKit/ConnectionState.h
    include/AstroController/ControlSurfaceKit/FeedbackPlanning.h
    src/DeviceContracts.cpp
    src/BindingContext.cpp
    src/ConnectionState.cpp
    src/FeedbackPlanning.cpp
)

add_library(Astro::ControlSurfaceKit ALIAS ControlSurfaceKit)

target_compile_features(ControlSurfaceKit PUBLIC cxx_std_20)

target_include_directories(ControlSurfaceKit
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Strict architecture boundary: ControlSurfaceKit depends ONLY on Qt6::Core.
# Zero dependencies on SurfacePlugins, MIDI, GUI, or any hardware device.
target_link_libraries(ControlSurfaceKit
    PUBLIC
        Qt6::Core
)
