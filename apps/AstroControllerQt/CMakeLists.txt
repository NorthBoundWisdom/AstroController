qt_add_executable(AstroControllerQt
    src/main.cpp
    resource.qrc
)

qt_add_qml_module(AstroControllerQt
    URI AstroControllerQt
    VERSION 1.0
    RESOURCE_PREFIX "/"
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/AstroControllerQt"
    NO_CACHEGEN
    IMPORT_PATH
        "${CMAKE_BINARY_DIR}/_deps/geocontrols/Controls"
        "${CMAKE_BINARY_DIR}/_deps/geocontrols/AppShell"
    DEPENDENCIES GeoControls GeoControls.AppShell
    QML_FILES
        qml/AppearancePalette.qml
        qml/Main.qml
        qml/HeaderBar.qml
        qml/DeviceTabRail.qml
        qml/WorkspaceTabs.qml
        qml/InspectorPane.qml
        qml/ConsoleSlider.qml
        qml/ConnectionDialog.qml
        qml/panels/LedButtonControl.qml
        qml/panels/RotaryEncoderKnob.qml
        qml/panels/MotorFaderControl.qml
        qml/panels/FaderDraft.qml
        qml/panels/FaderDraftArea.qml
        qml/panels/SevenSegmentDisplay.qml
        qml/panels/FaderPortPanel.qml
        qml/panels/XTouchOnePanel.qml
        qml/panels/XTouchCompactPanel.qml
        qml/panels/BCR2000Panel.qml
        qml/panels/Command8Panel.qml
        qml/panels/MiraboxM18Panel.qml
)

# Static GeoControls modules are registered explicitly in GeoControlsSetup.cpp.
set_property(TARGET AstroControllerQt PROPERTY _QT_QML_PLUGINS_IMPORTED TRUE)

target_link_libraries(AstroControllerQt
    PRIVATE
        Astro::ConsoleUI
        GeoControls::Controls
        GeoControls::AppShell
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

target_compile_definitions(AstroControllerQt
    PRIVATE
        ASTROCONTROLLER_QT_VERSION="${PROJECT_VERSION}"
)

if(APPLE)
    set(ASTROCONTROLLER_MACOS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/app-icon.icns")
    set_source_files_properties("${ASTROCONTROLLER_MACOS_ICON}" PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
    target_sources(AstroControllerQt PRIVATE "${ASTROCONTROLLER_MACOS_ICON}")
    set_target_properties(AstroControllerQt PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "AstroController"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.northboundwisdom.AstroControllerQt"
        MACOSX_BUNDLE_ICON_FILE "app-icon.icns"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    )
elseif(WIN32)
    target_sources(AstroControllerQt PRIVATE resources/app-icon.rc)
    set_target_properties(AstroControllerQt PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
elseif(UNIX)
    set_target_properties(AstroControllerQt PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
        BUILD_WITH_INSTALL_RPATH FALSE
    )
endif()

# Cross-platform installation and Qt 6 QML runtime deployment (macOS / Windows / Linux).
install(TARGETS AstroControllerQt
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

get_filename_component(ASTROCONTROLLER_QT_CMAKE_DIR "${Qt6_DIR}" DIRECTORY)
get_filename_component(ASTROCONTROLLER_QT_CMAKE_DIR "${ASTROCONTROLLER_QT_CMAKE_DIR}" DIRECTORY)
get_filename_component(ASTROCONTROLLER_QT_PREFIX_DIR "${ASTROCONTROLLER_QT_CMAKE_DIR}" DIRECTORY)

if(APPLE)
    set(ASTROCONTROLLER_PLATFORM_PLUGIN_DIR "AstroControllerQt.app/Contents/PlugIns/platforms")
else()
    set(ASTROCONTROLLER_PLATFORM_PLUGIN_DIR "plugins/platforms")
endif()

include("${Qt6Gui_DIR}/Qt6QOffscreenIntegrationPluginTargets.cmake")
include("${Qt6Gui_DIR}/Qt6QMinimalIntegrationPluginTargets.cmake")
if(WIN32)
    install(FILES
        "${ASTROCONTROLLER_QT_PREFIX_DIR}/plugins/platforms/qoffscreen.dll"
        "${ASTROCONTROLLER_QT_PREFIX_DIR}/plugins/platforms/qminimal.dll"
        DESTINATION "${ASTROCONTROLLER_PLATFORM_PLUGIN_DIR}"
        CONFIGURATIONS Release RelWithDebInfo MinSizeRel
    )
    install(FILES
        "${ASTROCONTROLLER_QT_PREFIX_DIR}/plugins/platforms/qoffscreend.dll"
        "${ASTROCONTROLLER_QT_PREFIX_DIR}/plugins/platforms/qminimald.dll"
        DESTINATION "${ASTROCONTROLLER_PLATFORM_PLUGIN_DIR}"
        CONFIGURATIONS Debug
    )
else()
    install(IMPORTED_RUNTIME_ARTIFACTS Qt6::QOffscreenIntegrationPlugin Qt6::QMinimalIntegrationPlugin
        LIBRARY DESTINATION "${ASTROCONTROLLER_PLATFORM_PLUGIN_DIR}"
        RUNTIME DESTINATION "${ASTROCONTROLLER_PLATFORM_PLUGIN_DIR}"
    )
endif()

set(ASTROCONTROLLER_DEPLOY_OPTIONS)
if(WIN32)
    list(APPEND ASTROCONTROLLER_DEPLOY_OPTIONS --no-opengl-sw --no-system-d3d-compiler)
    if(Qt6_VERSION VERSION_GREATER_EQUAL "6.10")
        list(APPEND ASTROCONTROLLER_DEPLOY_OPTIONS --no-system-dxc-compiler)
    endif()
elseif(APPLE)
    list(APPEND ASTROCONTROLLER_DEPLOY_OPTIONS -always-overwrite)
endif()

qt_generate_deploy_qml_app_script(
    TARGET AstroControllerQt
    OUTPUT_SCRIPT ASTROCONTROLLER_DEPLOY_SCRIPT
    NO_TRANSLATIONS
    NO_COMPILER_RUNTIME
    DEPLOY_TOOL_OPTIONS ${ASTROCONTROLLER_DEPLOY_OPTIONS}
)
install(SCRIPT "${ASTROCONTROLLER_DEPLOY_SCRIPT}")
