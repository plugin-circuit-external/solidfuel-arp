# solidArp as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs the submodule common.
cmake_minimum_required(VERSION 3.25)
project(solidfuel-arp-wclap VERSION 0.3.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="solidArp" JucePlugin_Desc="solidArp" JucePlugin_Manufacturer="SolidFuel"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/Source")
set(BUNDLE "${CMAKE_BINARY_DIR}/solidfuel-arp.wclap")

# The original's version.hpp, for the About window
block()
    set(PLUGIN_PRODUCT_NAME "solidArp")
    set(PLUGIN_NAME_UPPER "SOLIDARP")
    set(GIT_SHORT_HASH "7ab516f")
    configure_file("${SRC}/version.hpp.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp" @ONLY)
endblock()

add_library(solidarp_processor OBJECT "${SRC}/HashRandom.cpp" "${SRC}/ParamData.cpp" "${SRC}/ProcessorParameters.cpp"
    "${SRC}/Processor/processing.cpp" "${SRC}/Processor/setup.cpp")
target_include_directories(solidarp_processor PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}" "${ROOT}/common"
    "${ROOT}/external/TinySHA1")
target_compile_definitions(solidarp_processor PUBLIC SF_DEBUG=0
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:SOLIDARP_HEADLESS=1>)
target_compile_options(solidarp_processor PRIVATE -w)
target_link_libraries(solidarp_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    file(GLOB GUI "${SRC}/EditorComponent/*.cpp")
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    add_executable(solidarp_editor editor.cpp "${SRC}/PluginEditor.cpp" ${GUI} "${ROOT}/common/solidfuel/solidfuel.cpp" ${WEB_FONTS})
    target_compile_options(solidarp_editor PRIVATE -w)
    target_link_libraries(solidarp_editor PRIVATE solidarp_processor)
    circuit_forge_editor(solidarp_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(solidarp_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(solidarp_module PRIVATE solidarp_processor)
    circuit_forge_module(solidarp_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET solidarp_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()
