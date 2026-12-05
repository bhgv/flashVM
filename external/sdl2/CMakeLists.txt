# Copyright (c) 2026 bhgv
# EN: Use the bundled SDL2 display and audio SDK with the target toolchain.
# RU: Собирать встроенную SDL2 для вывода и звука инструментами целевой системы.
cmake_minimum_required(VERSION 3.10)
set(fvm_upstream_file CMakeLists.txt)
include(ResolveSources.cmake)
fvm_resolve_sdl2_sources(sdl2_sources)
set(fvm_upstream_root "${sdl2_sources}")
include(../Upstream.cmake)
unset(fvm_upstream_root)
set(SDL_TEST OFF)
set(SDL_TESTS OFF)
set(SDL2_DISABLE_INSTALL ON)
set(SDL_STATIC_PIC ON)
# SDLActivity loads SDL2 by name before entering the native player module.
if(ANDROID)
    set(SDL_SHARED ON)
    set(SDL_STATIC OFF)
    set(sdl_target SDL2)
else()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
    set(sdl_target SDL2-static)
endif()
# CMP0077 first appeared in 3.13. Older CMake option() calls read cache values.
if(CMAKE_VERSION VERSION_LESS 3.13)
    foreach(sdl_option SDL_TEST SDL_TESTS SDL2_DISABLE_INSTALL SDL_STATIC_PIC SDL_SHARED SDL_STATIC)
        set(${sdl_option} "${${sdl_option}}" CACHE BOOL "Bundled SDL2 build option" FORCE)
    endforeach()

    # SDL2 uses INTERFACE link directories for its optional display SDKs.
    function(target_link_directories target visibility)
        set(prefix "-L")
        if(MSVC)
            set(prefix "-LIBPATH:")
        endif()
        foreach(directory IN LISTS ARGN)
            target_link_libraries("${target}" "${visibility}" "${prefix}${directory}")
        endforeach()
    endfunction()

    # find_program(REQUIRED) is newer than 3.10. Wayland generation is optional
    # and needs a host scanner even when the target's Wayland library exists.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_program(WAYLAND_SCANNER NAMES wayland-scanner)
        if(NOT WAYLAND_SCANNER)
            set(SDL_WAYLAND OFF CACHE BOOL "Build the SDL2 Wayland driver" FORCE)
        endif()
    endif()
endif()
add_subdirectory("${sdl2_sources}" "${CMAKE_CURRENT_BINARY_DIR}/upstream" EXCLUDE_FROM_ALL)
# Upstream headers use SDK-sized integer constants in inline helpers.
get_target_property(sdl_headers "${sdl_target}" INTERFACE_INCLUDE_DIRECTORIES)
set_property(TARGET "${sdl_target}" APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${sdl_headers}")
