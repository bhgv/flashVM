# Copyright (c) 2026 bhgv
# EN: Use the bundled SDL2 display and audio SDK with the target toolchain.
# RU: Собирать встроенную SDL2 для вывода и звука инструментами целевой системы.
cmake_minimum_required(VERSION 3.18)
set(fvm_upstream_file CMakeLists.txt)
include(../Upstream.cmake)
set(SDL_TEST OFF)
set(SDL_TESTS OFF)
set(SDL2_DISABLE_INSTALL ON)
set(SDL_STATIC_PIC ON)
# SDLActivity loads SDL2 by name before entering the native player module.
if(ANDROID)
    set(SDL_SHARED ON)
    set(SDL_STATIC OFF)
else()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
endif()
add_subdirectory(upstream EXCLUDE_FROM_ALL)
# Upstream headers use SDK-sized integer constants in inline helpers.
get_target_property(sdl_target SDL2::SDL2 ALIASED_TARGET)
get_target_property(sdl_headers "${sdl_target}" INTERFACE_INCLUDE_DIRECTORIES)
set_property(TARGET "${sdl_target}" APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${sdl_headers}")
