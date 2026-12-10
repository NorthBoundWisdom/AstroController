add_library(SurfacePlugins STATIC
    include/AstroController/SurfacePlugins/ParameterContracts.h
    include/AstroController/SurfacePlugins/SurfaceControlSession.h
    include/AstroController/SurfacePlugins/SurfaceControlTools.h
    include/AstroController/SurfacePlugins/BusinessPlugins.h
    src/ParameterContracts.cpp
    src/SurfaceControlSession.cpp
    src/SurfaceControlTools.cpp
    src/BusinessPlugins.cpp
)
add_library(Astro::SurfacePlugins ALIAS SurfacePlugins)

target_include_directories(SurfacePlugins
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(SurfacePlugins
    PUBLIC
        Qt6::Core
)

target_compile_features(SurfacePlugins PUBLIC cxx_std_20)
