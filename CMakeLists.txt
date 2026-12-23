cmake_minimum_required(VERSION 3.22)

# macOS: native Apple Silicon po defaultu; MF_UNIVERSAL=ON → arm64 + x86_64
option(MF_UNIVERSAL "macOS: build universal binary (arm64 + x86_64)" OFF)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    if(MF_UNIVERSAL)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()

project(MALFUNCTION VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MF_BUILD_PLUGIN "Build the JUCE plugin (VST3/AU/Standalone)" ON)
option(MF_BUILD_TESTS  "Build unit tests (Catch2)" ON)
option(MF_WEB_GUI      "Use the WebView GUI (OFF = generic JUCE editor, no WebKit/WebView2 needed)" ON)
option(MF_BUILD_BENCH  "Build the mf_bench CPU benchmark" ON)
option(MF_COPY_PLUGIN  "Copy built plugins to the system plugin folders" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(MfCompilerSettings)

# 1) Platformski nezavisna DSP biblioteka (bez JUCE-a)
add_subdirectory(source/dsp)
if(MF_BUILD_BENCH)
    add_executable(mf_bench bench/bench.cpp)
    target_include_directories(mf_bench PRIVATE ${PROJECT_SOURCE_DIR}/source)
    target_link_libraries(mf_bench PRIVATE mf_dsp mf_compiler_settings)
endif()

# 2) Plugin (JUCE)
if(MF_BUILD_PLUGIN)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/JUCE/CMakeLists.txt")
        message(FATAL_ERROR "JUCE nije preuzet. Pokreni: git submodule update --init --depth 1")
    endif()
    add_subdirectory(external/JUCE EXCLUDE_FROM_ALL)
    add_subdirectory(source/plugin)
endif()

# 3) Testovi
if(MF_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
