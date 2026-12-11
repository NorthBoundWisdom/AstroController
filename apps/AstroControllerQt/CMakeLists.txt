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
        qml/ModeBar.qml
        qml/HeaderBar.qml
        qml/WorkspaceTabs.qml
        qml/InspectorPane.qml
        qml/ConnectionDialog.qml
        qml/panels/LedButtonControl.qml
        qml/panels/RotaryEncoderKnob.qml
        qml/panels/MotorFaderControl.qml
        qml/panels/SevenSegmentDisplay.qml
        qml/panels/FaderPortPanel.qml
        qml/panels/XTouchOnePanel.qml
        qml/panels/XTouchCompactPanel.qml
        qml/panels/BCR2000Panel.qml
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
endif()
