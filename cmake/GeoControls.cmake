# Wire NorthBoundWisdom/GeoControls into AstroController without performing
# network I/O during CMake configure. configs/qt_workflow.py materializes the
# pinned checkout under build/dependencies/GeoControls (or passes an explicit
# GEOCONTROLS_SOURCE_ROOT).

function(astrocontroller_add_geocontrols)
    set(GEOCONTROLS_SOURCE_ROOT "" CACHE PATH "Path to a local NorthBoundWisdom/GeoControls checkout")

    set(_geocontrols_root "")
    if(GEOCONTROLS_SOURCE_ROOT)
        set(_geocontrols_root "${GEOCONTROLS_SOURCE_ROOT}")
    elseif(DEFINED ENV{GEOCONTROLS_SOURCE_ROOT} AND NOT "$ENV{GEOCONTROLS_SOURCE_ROOT}" STREQUAL "")
        set(_geocontrols_root "$ENV{GEOCONTROLS_SOURCE_ROOT}")
    elseif(EXISTS "${CMAKE_SOURCE_DIR}/build/dependencies/GeoControls/CMakeLists.txt")
        set(_geocontrols_root "${CMAKE_SOURCE_DIR}/build/dependencies/GeoControls")
    endif()

    if(NOT _geocontrols_root)
        message(
            FATAL_ERROR
            "GeoControls checkout was not found. Configure via "
            "'python3 -B configs/qt_workflow.py config' or pass -DGEOCONTROLS_SOURCE_ROOT=<path>."
        )
    endif()

    get_filename_component(_geocontrols_root "${_geocontrols_root}" REALPATH)

    foreach(_required_file IN ITEMS
        "CMakeLists.txt"
        "Controls/CMakeLists.txt"
        "AppShell/CMakeLists.txt"
        "LICENSE"
    )
        if(NOT EXISTS "${_geocontrols_root}/${_required_file}")
            message(
                FATAL_ERROR
                "GeoControls checkout at '${_geocontrols_root}' is missing '${_required_file}'."
            )
        endif()
    endforeach()

    set(ASTROCONTROLLER_GEOCONTROLS_SOURCE_ROOT "${_geocontrols_root}" CACHE INTERNAL
        "Resolved GeoControls checkout root" FORCE)

    set(GEOCONTROLS_BUILD_DEMO OFF CACHE BOOL "Disable GeoControls GuiDemo" FORCE)
    set(GEOCONTROLS_INSTALL_SDK OFF CACHE BOOL "Disable GeoControls SDK install" FORCE)

    message(STATUS "AstroController: using GeoControls from ${_geocontrols_root}")
    add_subdirectory("${_geocontrols_root}" "${CMAKE_BINARY_DIR}/_deps/geocontrols" EXCLUDE_FROM_ALL)

    if(TARGET GeoControlsControls AND NOT TARGET GeoControls::Controls)
        add_library(GeoControls::Controls ALIAS GeoControlsControls)
    endif()
    if(TARGET GeoControlsAppShell AND NOT TARGET GeoControls::AppShell)
        add_library(GeoControls::AppShell ALIAS GeoControlsAppShell)
    endif()
endfunction()
