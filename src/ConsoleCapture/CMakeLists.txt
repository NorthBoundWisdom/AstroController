add_library(ConsoleCapture STATIC
    include/AstroController/ConsoleCapture/MIDIFramer.h
    include/AstroController/ConsoleCapture/CaptureSession.h
    src/MIDIFramer.cpp
    src/CaptureSession.cpp
)

add_library(Astro::ConsoleCapture ALIAS ConsoleCapture)

target_include_directories(ConsoleCapture
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(ConsoleCapture
    PUBLIC
        Qt6::Core
        Astro::ConsoleMIDI
)
