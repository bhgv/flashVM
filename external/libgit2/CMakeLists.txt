# Copyright (c) 2026 bhgv
# EN: Build the local Git object database used by DisVM tree volumes.
# RU: Собирать локальную объектную базу Git для томов DisVM.
cmake_minimum_required(VERSION 3.18)
set(fvm_upstream_file CMakeLists.txt)
include(../Upstream.cmake)
# Link the feature probes to distinguish a missing API from a declaration.
set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)
# Probes need the same POSIX declarations as the actual libgit2 sources.
if(UNIX)
    set(CMAKE_C_EXTENSIONS ON)
endif()
list(PREPEND CMAKE_MODULE_PATH "${FVM_EXTERNAL_ROOT}/cmake")
set(BUILD_TESTS OFF)
set(BUILD_CLI OFF)
set(USE_HTTPS OFF)
set(USE_SSH OFF)
set(USE_NTLMCLIENT OFF)
set(USE_ICONV OFF)
set(USE_BUNDLED_ZLIB OFF)
set(REGEX_BACKEND builtin)
add_subdirectory(upstream EXCLUDE_FROM_ALL)
target_include_directories(libgit2package SYSTEM INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/upstream/include>")
if(WIN32)
    # This static dependency does not need its shared-library version resource.
    get_target_property(libgit2_sources libgit2package SOURCES)
    list(FILTER libgit2_sources EXCLUDE REGEX "[.]rc$")
    set_property(TARGET libgit2package PROPERTY SOURCES "${libgit2_sources}")
endif()
