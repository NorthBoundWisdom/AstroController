add_library(ConsoleWorkspace STATIC
    include/AstroController/ConsoleWorkspace/WorkspaceModels.h
    include/AstroController/ConsoleWorkspace/ConsoleWorkspace.h
    src/WorkspaceModels.cpp
    src/ConsoleWorkspace.cpp
)

add_library(Astro::ConsoleWorkspace ALIAS ConsoleWorkspace)

target_include_directories(ConsoleWorkspace
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(ConsoleWorkspace
    PUBLIC
        Qt6::Core
)
