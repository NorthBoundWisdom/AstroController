# Platform-native MIDI backend detection (zero third-party MIDI dependencies).
# - macOS: CoreMIDI + CoreFoundation (Objective-C++ backend)
# - Linux: ALSA (libasound2-dev) when present; otherwise virtual loopback transport only
# - Windows: WinMM (winmm.lib)

function(astrocontroller_configure_midi_target target_name)
    if(APPLE)
        find_library(COREMIDI_FRAMEWORK CoreMIDI REQUIRED)
        find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
        target_compile_definitions(${target_name} PUBLIC ASTRO_HAVE_COREMIDI=1)
        target_link_libraries(${target_name} PRIVATE
            ${COREMIDI_FRAMEWORK}
            ${COREFOUNDATION_FRAMEWORK}
        )
    elseif(WIN32)
        target_compile_definitions(${target_name} PUBLIC ASTRO_HAVE_WINMM=1)
        target_link_libraries(${target_name} PRIVATE winmm)
    elseif(UNIX)
        find_package(ALSA QUIET)
        if(ALSA_FOUND)
            message(STATUS "AstroController: ALSA found (${ALSA_LIBRARIES}); enabling Linux ALSA MIDI backend")
            target_compile_definitions(${target_name} PUBLIC ASTRO_HAVE_ALSA=1)
            target_include_directories(${target_name} PRIVATE ${ALSA_INCLUDE_DIRS})
            target_link_libraries(${target_name} PRIVATE ${ALSA_LIBRARIES})
        else()
            message(STATUS "AstroController: ALSA headers not found; building Linux ConsoleMIDI with virtual loopback backend only")
            target_compile_definitions(${target_name} PUBLIC ASTRO_HAVE_ALSA=0)
        endif()
    endif()
endfunction()
