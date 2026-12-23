add_library(ConsoleMIDI STATIC
    include/AstroController/ConsoleMIDI/UniversalPackets.h
    include/AstroController/ConsoleMIDI/MIDITransport.h
    include/AstroController/ConsoleMIDI/DeviceMatcher.h
    include/AstroController/ConsoleMIDI/AutoConnection.h
    include/AstroController/ConsoleMIDI/VirtualMIDI.h
    src/VirtualMIDI.cpp
    src/UniversalPackets.cpp
    src/MIDITransport.cpp
    src/DeviceMatcher.cpp
    src/AutoConnection.cpp
)

add_library(Astro::ConsoleMIDI ALIAS ConsoleMIDI)

if(APPLE)
    target_sources(ConsoleMIDI PRIVATE src/CoreMIDIBackend.mm src/CoreVirtualMIDI.mm)
elseif(WIN32)
    target_sources(ConsoleMIDI PRIVATE src/WinMMBackend.cpp)
    # Offline: use locally projected Windows.Devices.Midi2 headers when available.
    find_path(ASTRO_MIDI2_INCLUDE_DIR winrt/Windows.Devices.Midi2.Transports.Virtual.h
        HINTS ENV ASTRO_MIDI2_INCLUDE_DIR)
    if(ASTRO_MIDI2_INCLUDE_DIR)
        target_sources(ConsoleMIDI PRIVATE src/WindowsVirtualMIDI.cpp)
        target_include_directories(ConsoleMIDI SYSTEM PRIVATE "${ASTRO_MIDI2_INCLUDE_DIR}")
        target_compile_definitions(ConsoleMIDI PRIVATE ASTRO_HAVE_WINDOWS_MIDI_SERVICES=1)
        target_link_libraries(ConsoleMIDI PRIVATE windowsapp)
    else()
        message(STATUS "Windows MIDI Services headers missing. Set ASTRO_MIDI2_INCLUDE_DIR to enable Mock publication.")
    endif()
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
