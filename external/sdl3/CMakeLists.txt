# Copyright (c) 2026 bhgv
# EN: Build the pinned static SDL3 SDK for the optional GPU demonstration.
# RU: Сборка закреплённого статического SDK SDL3 для демонстрации GPU.
cmake_minimum_required(VERSION 3.16)

# SDL's source includes platform stubs that are empty on other hosts.
# Apply FlashVM's compiler policy to its own sources only.
get_directory_property(flashvm_compile_options COMPILE_OPTIONS)
list(REMOVE_ITEM flashvm_compile_options -Wall -Wextra -pedantic-errors
    "$<$<COMPILE_LANGUAGE:C>:-Werror=implicit-function-declaration>")
set_property(DIRECTORY PROPERTY COMPILE_OPTIONS "${flashvm_compile_options}")

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(flashvm_sdl3
    URL https://www.libsdl.org/release/SDL3-3.4.22.tar.gz
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_TESTS OFF)
set(SDL_EXAMPLES OFF)
set(SDL_INSTALL OFF)
FetchContent_MakeAvailable(flashvm_sdl3)
