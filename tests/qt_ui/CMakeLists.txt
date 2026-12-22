add_executable(test_qt_ui tst_console_panels.cpp)

target_link_libraries(test_qt_ui PRIVATE
    Qt6::QuickTest
    Astro::ConsoleUI
    Qt6::Qml
    Qt6::Quick
)

target_compile_definitions(test_qt_ui PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    ASTRO_PANELS_DIR="${CMAKE_SOURCE_DIR}/apps/AstroControllerQt/qml/panels"
)

add_test(NAME test_qt_ui COMMAND test_qt_ui)
set_tests_properties(test_qt_ui PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic"
)
