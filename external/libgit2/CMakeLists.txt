# Copyright (c) 2026 bhgv
# EN: Build the local Git object database used by DisVM tree volumes.
# RU: Собирать локальную объектную базу Git для томов DisVM.
cmake_minimum_required(VERSION 3.10)
include(../cmake/ResolveSources.cmake)
# libgit2 v1.9.7, matching the upstream gitlink.
set(revision "49e408b3208bc3093757a1c2db938d3590f3f412")
fvm_resolve_sources(git2_source "libgit2-${revision}"
    "https://codeload.github.com/libgit2/libgit2/tar.gz/${revision}"
    "173c45822177d73bb1a97555d864ad04a3e0486eb0bc3455443a4669a35d8aa2")
set(fvm_upstream_file CMakeLists.txt)
set(fvm_upstream_root "${git2_source}")
include(../Upstream.cmake)
unset(fvm_upstream_root)
configure_file("${git2_source}/COPYING" "${CMAKE_CURRENT_BINARY_DIR}/COPYING" COPYONLY)
# Link the feature probes to distinguish a missing API from a declaration.
set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)
# Probes need the same POSIX declarations as the actual libgit2 sources.
if(UNIX)
    set(CMAKE_C_EXTENSIONS ON)
endif()
list(INSERT CMAKE_MODULE_PATH 0 "${FVM_EXTERNAL_ROOT}/cmake")
set(BUILD_TESTS OFF)
set(BUILD_CLI OFF)
set(USE_HTTPS OFF)
set(USE_SSH OFF)
set(USE_NTLMCLIENT OFF)
set(USE_ICONV OFF)
set(USE_BUNDLED_ZLIB OFF)
set(REGEX_BACKEND builtin)
if(CMAKE_VERSION VERSION_LESS 3.13)
    foreach(option BUILD_SHARED_LIBS BUILD_TESTS BUILD_CLI USE_NTLMCLIENT USE_ICONV USE_BUNDLED_ZLIB CMAKE_C_EXTENSIONS)
        if(DEFINED ${option})
            set(${option} "${${option}}" CACHE BOOL "Bundled libgit2 build option" FORCE)
        endif()
    endforeach()
    foreach(option USE_HTTPS USE_SSH REGEX_BACKEND)
        set(${option} "${${option}}" CACHE STRING "Bundled libgit2 backend" FORCE)
    endforeach()
endif()
add_subdirectory("${git2_source}" upstream EXCLUDE_FROM_ALL)
target_include_directories(libgit2package SYSTEM INTERFACE "$<BUILD_INTERFACE:${git2_source}/include>")
if(WIN32)
    # This static dependency does not need its shared-library version resource.
    get_target_property(libgit2_sources libgit2package SOURCES)
    list(FILTER libgit2_sources EXCLUDE REGEX "[.]rc$")
    set_property(TARGET libgit2package PROPERTY SOURCES "${libgit2_sources}")
endif()
