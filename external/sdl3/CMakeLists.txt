# Copyright (c) 2026 bhgv
# EN: Build the pinned static SDL3 SDK for the optional GPU demonstration.
# RU: Сборка закреплённого статического SDK SDL3 для демонстрации GPU.
cmake_minimum_required(VERSION 3.10)

include(../cmake/ResolveSources.cmake)
fvm_resolve_sources(sdl3_sources SDL3-3.4.22
    https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
    60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    https://www.libsdl.org/release/SDL3-3.4.22.tar.gz)
set(fvm_upstream_file CMakeLists.txt)
set(fvm_upstream_root "${sdl3_sources}")
include(../Upstream.cmake)

set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_TESTS OFF)
set(SDL_EXAMPLES OFF)
set(SDL_INSTALL OFF)
if(CMAKE_VERSION VERSION_LESS 3.16)
    foreach(option SDL_SHARED SDL_STATIC SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL)
        set(${option} "${${option}}" CACHE BOOL "Bundled SDL3 build option" FORCE)
    endforeach()
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_VERSION VERSION_LESS 3.16)
    include(PrepareSources.cmake)
    fvm_prepare_sdl3_sources(sdl3_sources "${sdl3_sources}")
endif()
add_subdirectory("${sdl3_sources}" "${CMAKE_CURRENT_BINARY_DIR}/sdk" EXCLUDE_FROM_ALL)
