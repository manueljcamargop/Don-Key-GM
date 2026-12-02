cmake_minimum_required(VERSION 3.22)

# ---------------------------------------------------------------------------
# Plataforma (debe ir antes de project())
# ---------------------------------------------------------------------------
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
endif()

# Windows: runtime estático (/MT), sin redistributables.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ÚNICO lugar donde se define la versión de Don-Key GM.
project(DonKeyGM VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(DKGM_BUILD_TESTS "Compilar las pruebas" ON)

add_subdirectory(libs/JUCE)

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
juce_add_plugin(DonKeyGM
    VERSION                  ${PROJECT_VERSION}
    COMPANY_NAME             "Don-Key"
    BUNDLE_ID                "com.mj.donkeygm"
    PRODUCT_NAME             "Don-Key GM"
    PLUGIN_MANUFACTURER_CODE Mjsy
    PLUGIN_CODE              Dkgm
    FORMATS                  VST3
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    VST3_CATEGORIES          Instrument Sampler)

# Logo de Don-Key, créditos y catálogo de sonidos, embebidos en el binario.
juce_add_binary_data(DonKeyGMData
    HEADER_NAME DonKeyGMData.h
    NAMESPACE DonKeyGMData
    SOURCES assets/don-key-icon-256.png data/CREDITS.txt Resources/Sounds/catalog.json)

set(DKGM_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/engine/SoundLibrary.cpp
    Source/engine/SoundEngine.cpp
    Source/engine/TsfImpl.cpp
    Source/ui/MJLookAndFeel.cpp
    Source/ui/Widgets.cpp
    Source/ui/Keyboard.cpp
    Source/ui/AboutPanel.cpp)

set(DKGM_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_sources(DonKeyGM PRIVATE ${DKGM_SOURCES})
target_include_directories(DonKeyGM PRIVATE Source third_party)
target_compile_definitions(DonKeyGM PRIVATE ${DKGM_DEFINITIONS})

target_link_libraries(DonKeyGM
    PRIVATE
        DonKeyGMData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Si cambian los sonidos, se vuelve a enlazar el plugin para que se copien de nuevo.
file(GLOB DKGM_SOUND_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Sounds/*.sf3")
set_property(TARGET DonKeyGM_VST3 APPEND PROPERTY LINK_DEPENDS ${DKGM_SOUND_FILES})

# Sonidos dentro del bundle (Contents/Resources/Sounds), antes de firmar.
add_custom_command(TARGET DonKeyGM_VST3 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>/Contents/Resources/Sounds"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Sounds" "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>/Contents/Resources/Sounds"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/licenses" "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>/Contents/Resources/Licenses"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>/Contents/Resources/Licenses/LICENSE-AGPLv3.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/data/CREDITS.txt" "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>/Contents/Resources/Licenses/CREDITS.txt"
    COMMENT "Copiando sonidos y licencias al bundle"
    VERBATIM)

# Firma ad-hoc del bundle en macOS.
if(APPLE)
    add_custom_command(TARGET DonKeyGM_VST3 POST_BUILD
        COMMAND codesign --force --deep --sign - "$<TARGET_BUNDLE_DIR:DonKeyGM_VST3>"
        COMMENT "Firma ad-hoc de Don-Key GM.vst3"
        VERBATIM)
endif()

# ---------------------------------------------------------------------------
# Pruebas: carga y render de los 136 sonidos, estado, MIDI y captura de la interfaz.
# ---------------------------------------------------------------------------
if(DKGM_BUILD_TESTS)
    juce_add_console_app(DonKeyGMTests PRODUCT_NAME "DonKeyGMTests")
    target_sources(DonKeyGMTests PRIVATE ${DKGM_SOURCES} Tests/TestMain.cpp)
    target_include_directories(DonKeyGMTests PRIVATE Source third_party)
    target_compile_definitions(DonKeyGMTests PRIVATE
        ${DKGM_DEFINITIONS}
        JucePlugin_Name="Don-Key GM"
        JucePlugin_VersionString="${PROJECT_VERSION}"
        DKGM_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(DonKeyGMTests PRIVATE
        DonKeyGMData
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
