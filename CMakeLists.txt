cmake_minimum_required(VERSION 3.24)

set(ASTROCONTROLLER_RELEASE_VERSION "0.1.0" CACHE STRING "Numeric release version MAJOR.MINOR.PATCH")
set(ASTROCONTROLLER_VERSION "${ASTROCONTROLLER_RELEASE_VERSION}")
if(APPLE)
    project(AstroController VERSION ${ASTROCONTROLLER_VERSION} LANGUAGES CXX OBJCXX)
else()
    project(AstroController VERSION ${ASTROCONTROLLER_VERSION} LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Place all executables in a predictable top-level bin/ directory while preserving
# macOS .app bundle layout for AstroControllerQt.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Follow Qt6 QML plugin pattern: avoid static auto-plugin
# link explosions and register GeoControls explicitly in GeoControlsSetup.cpp.
set(QT_SKIP_AUTO_PLUGIN_INCLUSION ON)
set(QT_SKIP_AUTO_QML_PLUGIN_INCLUSION ON)

# Windows builds without the Vulkan SDK installed still pull in WrapVulkanHeaders
# via Qt6GuiConfig.cmake unless the target exists.
if(WIN32 AND NOT TARGET WrapVulkanHeaders::WrapVulkanHeaders)
    add_library(WrapVulkanHeaders::WrapVulkanHeaders INTERFACE IMPORTED)
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    QuickDialogs2
    Svg
    Test
    QuickTest
)
qt_standard_project_setup(REQUIRES 6.8)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(GeoControls)
include(PlatformMIDI)
include(CTest)

astrocontroller_add_geocontrols()

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8 /EHsc)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Shared layered libraries (strictly acyclic dependency graph)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/SurfacePlugins/CMakeLists.txt")
    add_subdirectory(src/SurfacePlugins)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ControlSurfaceKit/CMakeLists.txt")
    add_subdirectory(src/ControlSurfaceKit)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ConsoleMIDI/CMakeLists.txt")
    add_subdirectory(src/ConsoleMIDI)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ConsoleCapture/CMakeLists.txt")
    add_subdirectory(src/ConsoleCapture)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ConsoleWorkspace/CMakeLists.txt")
    add_subdirectory(src/ConsoleWorkspace)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ConsoleSurfaceHost/CMakeLists.txt")
    add_subdirectory(src/ConsoleSurfaceHost)
endif()

# Strictly isolated hardware device adapters (ZERO cross-device dependencies)
foreach(_device_dir IN ITEMS FaderPort XTouchOne XTouchCompact BCR2000 Command8 MiraboxM18)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/${_device_dir}/CMakeLists.txt")
        add_subdirectory("src/Devices/${_device_dir}")
    endif()
endforeach()

# Qt Quick + GeoControls Desktop UI & Headless CLIs
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/ConsoleUI/CMakeLists.txt")
    add_subdirectory(src/ConsoleUI)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/apps/AstroControllerQt/CMakeLists.txt")
    add_subdirectory(apps/AstroControllerQt)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/apps/cli/CMakeLists.txt")
    add_subdirectory(apps/cli)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    add_subdirectory(tests)
endif()
