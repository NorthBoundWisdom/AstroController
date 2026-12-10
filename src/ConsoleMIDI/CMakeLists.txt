add_library(ConsoleMIDI STATIC
    include/AstroController/ConsoleMIDI/UniversalPackets.h
    include/AstroController/ConsoleMIDI/MIDITransport.h
    include/AstroController/ConsoleMIDI/DeviceMatcher.h
    include/AstroController/ConsoleMIDI/AutoConnection.h
    src/UniversalPackets.cpp
    src/MIDITransport.cpp
    src/DeviceMatcher.cpp
    src/AutoConnection.cpp
)

add_library(Astro::ConsoleMIDI ALIAS ConsoleMIDI)

if(APPLE)
    target_sources(ConsoleMIDI PRIVATE src/CoreMIDIBackend.mm)
elseif(WIN32)
    target_sources(ConsoleMIDI PRIVATE src/WinMMBackend.cpp)
elseif(UNIX)
    target_sources(ConsoleMIDI PRIVATE src/AlsaMIDIBackend.cpp)
endif()

target_include_directories(ConsoleMIDI
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(ConsoleMIDI
    PUBLIC
        Qt6::Core
)

astrocontroller_configure_midi_target(ConsoleMIDI)
