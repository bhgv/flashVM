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
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # EN: Populate the cache before setting an effective value for this build.
    # RU: Заполнить кэш перед выбором рабочего значения для этой сборки.
    option(SDL_WAYLAND "Use Wayland video driver" ON)
    if(SDL_WAYLAND AND (NOT DEFINED SDL_VIDEO OR SDL_VIDEO))
        # EN: Give a command-line scanner a type before SDL2's find_program runs.
        # RU: Задать тип сканера из командной строки до вызова find_program в SDL2.
        if(DEFINED WAYLAND_SCANNER)
            set(WAYLAND_SCANNER "${WAYLAND_SCANNER}" CACHE FILEPATH "Wayland protocol scanner")
        endif()
        include(Wayland.cmake)
        fvm_select_sdl2_wayland("${sdl2_sources}")
    endif()
endif()
# EN: SDL2's Apple branch uses framework generator expressions from 3.24.
# RU: Apple-ветка SDL2 использует генераторные выражения frameworks из 3.24.
if(APPLE AND CMAKE_VERSION VERSION_LESS 3.24)
    include(PrepareAppleSources.cmake)
    fvm_prepare_sdl2_apple_sources(sdl2_sources "${sdl2_sources}")
endif()
add_subdirectory("${sdl2_sources}" "${CMAKE_CURRENT_BINARY_DIR}/upstream" EXCLUDE_FROM_ALL)
# Upstream headers use SDK-sized integer constants in inline helpers.
get_target_property(sdl_headers "${sdl_target}" INTERFACE_INCLUDE_DIRECTORIES)
set_property(TARGET "${sdl_target}" APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${sdl_headers}")
