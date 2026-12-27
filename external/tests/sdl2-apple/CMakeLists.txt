# Copyright (c) 2026 bhgv
# EN: Check the pinned Apple framework adaptation without requiring a Mac SDK.
# RU: Проверить адаптацию закреплённых Apple frameworks без SDK macOS.
cmake_minimum_required(VERSION 3.10)
project(fvm_sdl2_apple_adapter_check NONE)
include("../../sdl2/PrepareAppleSources.cmake")
# EN: Resolve from the wrapper's directory, not the test directory.
# RU: Разрешать исходники относительно каталога обёртки, не теста.
set(source "${CMAKE_CURRENT_SOURCE_DIR}/../../sdl2/upstream")
if(NOT EXISTS "${source}/CMakeLists.txt")
    message(FATAL_ERROR "Initialize external/sdl2/upstream before testing")
endif()
fvm_prepare_sdl2_apple_sources(result "${source}")
file(READ "${result}/CMakeLists.txt" adapted)
file(READ "${source}/CMakeLists.txt" original)
# EN: Check each original framework entry, including strong/weak variants.
# RU: Проверить каждую исходную запись framework, включая strong/weak.
string(REGEX MATCHALL "\\$<LINK_LIBRARY:(WEAK_)?FRAMEWORK,[A-Za-z0-9_]+>" entries "${original}")
list(LENGTH entries count)
if(NOT count EQUAL 20)
    message(FATAL_ERROR "Unexpected framework entry count: ${count}")
endif()
foreach(entry IN LISTS entries)
    string(REGEX REPLACE "\\$<LINK_LIBRARY:FRAMEWORK,([A-Za-z0-9_]+)>"
        "-Wl,-framework,\\1" flag "${entry}")
    string(REGEX REPLACE "\\$<LINK_LIBRARY:WEAK_FRAMEWORK,([A-Za-z0-9_]+)>"
        "-Wl,-weak_framework,\\1" flag "${flag}")
    string(REPLACE "Coremotion" "CoreMotion" flag "${flag}")
    string(FIND "${adapted}" "list(APPEND CMAKE_LIBS \"${flag}\")" at)
    if(at LESS 0)
        message(FATAL_ERROR "Missing adapted framework: ${entry}")
    endif()
endforeach()
if(adapted MATCHES "cmake_minimum_required\\(VERSION 3.24")
    message(FATAL_ERROR "New CMake gate remains")
endif()
message(STATUS "PASS: all ${count} strong/weak SDL2 links translated; no platform runtime claim")
