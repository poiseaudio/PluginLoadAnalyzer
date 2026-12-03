cmake_minimum_required(VERSION 3.22)

if(CMAKE_HOST_APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(PluginLoadAnalyzer VERSION 1.2.4 LANGUAGES C CXX)
include(CTest)

# Use the bundled dependency directly; builds never need a GitHub connection.
set(POISE_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE-9.0.2" CACHE PATH "Local JUCE 9.0.2 source")
if(NOT EXISTS "${POISE_JUCE_DIR}/modules/CMakeLists.txt"
   AND POISE_JUCE_DIR STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE-9.0.2"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE-9.0.2.tar.xz")
    message(STATUS "Extracting the bundled JUCE source (no download)")
    file(ARCHIVE_EXTRACT INPUT "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE-9.0.2.tar.xz"
         DESTINATION "${CMAKE_CURRENT_SOURCE_DIR}/vendor")
endif()
if(NOT EXISTS "${POISE_JUCE_DIR}/modules/CMakeLists.txt")
    message(FATAL_ERROR "JUCE is missing. Extract the complete source kit including the vendor folder.")
endif()
add_subdirectory("${POISE_JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce")
include(cmake/Vst3ScanCompatibility.cmake)

juce_add_gui_app(PluginLoadAnalyzer
    BUNDLE_ID "audio.poise.pluginloadanalyzer"
    COMPANY_NAME "Poise Audio"
    PRODUCT_NAME "Poise Plugin Load Analyzer"
    DESCRIPTION "Poise Audio plugin CPU and memory analyzer"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Poise-Icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Poise-Icon.png"
)
juce_generate_juce_header(PluginLoadAnalyzer)
target_sources(PluginLoadAnalyzer PRIVATE
    Source/Main.cpp
    Source/MainComponent.h
    Source/MainComponent.cpp
    Source/PoiseTheme.h
    Source/Branding.h
    Source/AnalyzerDefaults.h
    Source/PluginSearch.h
    Source/HostEngine.h
    Source/HostEngine.cpp
    Source/DashboardComponent.h
    Source/DashboardComponent.cpp
    Source/ComputerToleranceComponent.h
    Source/ComputerToleranceComponent.cpp
    Source/ReferenceModel.h
    Source/ReferenceModel.cpp
    Source/LoadColours.h
    Source/Scanner/PluginScanner.h
    Source/Scanner/PluginScanner.cpp
    Source/Scanner/PluginCacheLock.h
    Source/Scanner/PluginRegistry.h
    Source/Scanner/ScanPolicy.h
    Source/Scanner/ScanResult.h
)
target_compile_features(PluginLoadAnalyzer PRIVATE cxx_std_20)
target_include_directories(PluginLoadAnalyzer BEFORE PRIVATE "${POISE_VST3_OVERLAY}")
target_compile_definitions(PluginLoadAnalyzer PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_PLUGINHOST_VST3=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    DCCI_TEST_FILES=0
)
if(APPLE)
    target_compile_definitions(PluginLoadAnalyzer PRIVATE JUCE_PLUGINHOST_AU=1)
else()
    target_compile_definitions(PluginLoadAnalyzer PRIVATE JUCE_PLUGINHOST_AU=0)
endif()
target_link_libraries(PluginLoadAnalyzer PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# The original DCC-I scanner runs discovery out of process so a defective
# plugin cannot crash or hang the analyzer's main process.
juce_add_console_app(DCCIScanWorker
    BUNDLE_ID "audio.poise.pluginloadanalyzer.scanner"
    COMPANY_NAME "Poise Audio"
    PRODUCT_NAME "PoiseScanWorker"
)
set_target_properties(DCCIScanWorker PROPERTIES OUTPUT_NAME "PoiseScanWorker")
juce_generate_juce_header(DCCIScanWorker)
target_sources(DCCIScanWorker PRIVATE Source/Scanner/PluginScanWorker.cpp)
target_compile_features(DCCIScanWorker PRIVATE cxx_std_20)
target_include_directories(DCCIScanWorker BEFORE PRIVATE "${POISE_VST3_OVERLAY}")
target_compile_definitions(DCCIScanWorker PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_VST3_CAN_REPLACE_VST2=0
)
if(APPLE)
    target_compile_definitions(DCCIScanWorker PRIVATE JUCE_PLUGINHOST_AU=1)
else()
    target_compile_definitions(DCCIScanWorker PRIVATE JUCE_PLUGINHOST_AU=0)
endif()
target_link_libraries(DCCIScanWorker PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
add_dependencies(PluginLoadAnalyzer DCCIScanWorker)
# Re-bundle after a helper-only update too; a target dependency alone does not
# rerun the app's POST_BUILD step when its own objects did not change.
set_property(TARGET PluginLoadAnalyzer APPEND PROPERTY LINK_DEPENDS "$<TARGET_FILE:DCCIScanWorker>")
add_custom_command(TARGET PluginLoadAnalyzer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:DCCIScanWorker>"
        "$<TARGET_FILE_DIR:PluginLoadAnalyzer>/$<TARGET_FILE_NAME:DCCIScanWorker>"
    COMMENT "Bundling the isolated Poise Audio scanner helper"
)

if(BUILD_TESTING)
add_executable(ReferenceModelTests
    Tests/ReferenceModelTests.cpp
    Source/ReferenceModel.cpp
)
target_compile_features(ReferenceModelTests PRIVATE cxx_std_20)
add_test(NAME ReferenceModelTests COMMAND ReferenceModelTests)

juce_add_console_app(AnalyzerBehaviorTests PRODUCT_NAME "AnalyzerBehaviorTests")
target_sources(AnalyzerBehaviorTests PRIVATE Tests/AnalyzerBehaviorTests.cpp)
target_compile_features(AnalyzerBehaviorTests PRIVATE cxx_std_20)
target_compile_definitions(AnalyzerBehaviorTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(AnalyzerBehaviorTests PRIVATE juce::juce_audio_processors_headless juce::juce_recommended_config_flags)
add_test(NAME AnalyzerBehaviorTests COMMAND AnalyzerBehaviorTests)
add_test(NAME ScannerSelfTest COMMAND DCCIScanWorker --self-test)
endif()

if(MSVC)
    foreach(target PluginLoadAnalyzer DCCIScanWorker ReferenceModelTests AnalyzerBehaviorTests)
        if(TARGET ${target})
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
            target_compile_options(${target} PRIVATE /utf-8)
        endif()
    endforeach()
endif()
if(WIN32)
    target_link_libraries(PluginLoadAnalyzer PRIVATE psapi)
    target_compile_definitions(PluginLoadAnalyzer PRIVATE NOMINMAX)
    target_compile_definitions(DCCIScanWorker PRIVATE NOMINMAX)
endif()
