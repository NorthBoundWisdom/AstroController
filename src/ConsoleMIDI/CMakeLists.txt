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
    set(ASTRO_MIDI2_RUNTIME_DIR "$ENV{ASTRO_MIDI2_RUNTIME_DIR}" CACHE PATH
        "Architecture-specific native runtime directory from the Windows.Devices.Midi2 NuGet package")
    if(ASTRO_MIDI2_RUNTIME_DIR AND NOT ASTRO_MIDI2_INCLUDE_DIR)
        message(FATAL_ERROR "ASTRO_MIDI2_RUNTIME_DIR requires ASTRO_MIDI2_INCLUDE_DIR")
    endif()
    if(ASTRO_MIDI2_INCLUDE_DIR)
        target_sources(ConsoleMIDI PRIVATE src/WindowsVirtualMIDI.cpp)
        target_include_directories(ConsoleMIDI SYSTEM PRIVATE "${ASTRO_MIDI2_INCLUDE_DIR}")
        target_compile_definitions(ConsoleMIDI PRIVATE ASTRO_HAVE_WINDOWS_MIDI_SERVICES=1)
        target_link_libraries(ConsoleMIDI PRIVATE windowsapp)
        if(ASTRO_MIDI2_RUNTIME_DIR)
            # C++/WinRT resolves the preview API next to the executable. All
            # desktop, CLI and test targets share the root runtime directory.
            set(_midi2_runtime)
            foreach(_name IN ITEMS Windows.Devices.Midi2.dll Windows.Devices.Midi2.pri)
                if(NOT EXISTS "${ASTRO_MIDI2_RUNTIME_DIR}/${_name}")
                    message(FATAL_ERROR "Missing ${_name} in ASTRO_MIDI2_RUNTIME_DIR")
                endif()
                list(APPEND _midi2_runtime "${ASTRO_MIDI2_RUNTIME_DIR}/${_name}")
            endforeach()
            set(_midi2_bin "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
            if(CMAKE_CONFIGURATION_TYPES)
                string(APPEND _midi2_bin "/$<CONFIG>")
            endif()
            add_custom_target(astro_midi2_runtime
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${_midi2_bin}"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${_midi2_runtime} "${_midi2_bin}"
                DEPENDS ${_midi2_runtime}
                VERBATIM)
            add_dependencies(ConsoleMIDI astro_midi2_runtime)
            install(FILES ${_midi2_runtime} DESTINATION bin)
        endif()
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
