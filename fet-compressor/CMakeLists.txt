cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Oldest macOS the plugin runs on")
project(FetCompressor VERSION 1.0.0 LANGUAGES C CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Plugin identity. Logic finds the plugin in saved projects by the two codes,
# so changing them later makes existing projects lose it.
set(FETCOMP_PRODUCT_NAME "FET Compressor" CACHE STRING "Name shown in Logic")
set(FETCOMP_COMPANY_NAME "SJO Audio" CACHE STRING "Manufacturer shown in Logic")
set(FETCOMP_BUNDLE_ID "com.sjoaudio.fetcompressor" CACHE STRING "Bundle identifier")
set(FETCOMP_MANUFACTURER_CODE "Sjoa" CACHE STRING "4 characters, first one uppercase")
set(FETCOMP_PLUGIN_CODE "Fetc" CACHE STRING "4 characters, at least one uppercase")

# The compressor itself: plain C++, no JUCE.
add_library(fetcomp_core STATIC src/core/FetCompressor.cpp)
target_include_directories(fetcomp_core PUBLIC src)
target_compile_options(fetcomp_core PRIVATE -Wall -Wextra -Wconversion)

enable_testing()
add_executable(fetcomp_tests tests/FetCompressorTests.cpp)
target_link_libraries(fetcomp_tests PRIVATE fetcomp_core)
add_test(NAME fetcomp_tests COMMAND fetcomp_tests)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.7.tar.gz
    URL_HASH SHA256=3c05d36036cd218d4102183e202175a73560b97b083ae3b31a39e02ea012d4d9
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(FetCompressor
    PRODUCT_NAME "${FETCOMP_PRODUCT_NAME}"
    COMPANY_NAME "${FETCOMP_COMPANY_NAME}"
    BUNDLE_ID "${FETCOMP_BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE "${FETCOMP_MANUFACTURER_CODE}"
    PLUGIN_CODE "${FETCOMP_PLUGIN_CODE}"
    FORMATS AU
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(FetCompressor PRIVATE
    src/plugin/OversampledCompressor.cpp
    src/plugin/Parameters.cpp
    src/plugin/PluginProcessor.cpp
    src/plugin/ui/Knob.cpp
    src/plugin/ui/PluginEditor.cpp
    src/plugin/ui/PushButton.cpp
    src/plugin/ui/RatioButtons.cpp
    src/plugin/ui/VuMeter.cpp)
target_include_directories(FetCompressor PRIVATE src/plugin)

target_compile_definitions(FetCompressor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(FetCompressor
    PRIVATE
        fetcomp_core
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Drives the whole plugin without a host. Given a .png path, it saves a picture of the interface instead;
# a second argument from 0 to 1 picks the ratio, and 1 also engages dirt.
add_executable(fetcomp_plugin_tests tests/PluginTests.cpp)
target_include_directories(fetcomp_plugin_tests PRIVATE $<TARGET_PROPERTY:FetCompressor,INCLUDE_DIRECTORIES>)
target_compile_definitions(fetcomp_plugin_tests PRIVATE $<TARGET_PROPERTY:FetCompressor,COMPILE_DEFINITIONS>)
target_link_libraries(fetcomp_plugin_tests PRIVATE FetCompressor)
add_test(NAME fetcomp_plugin_tests COMMAND fetcomp_plugin_tests)
