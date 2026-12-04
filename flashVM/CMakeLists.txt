# Copyright (c) 2026 bhgv
# EN: Configure core VM libraries, platform backends and explicit test groups.
# RU: Настройка библиотек VM, платформенных backends и отдельных групп тестов.
cmake_minimum_required(VERSION 3.10)
include(cmake/ProjectVersion.cmake)
project(FlashVM VERSION "${FVM_VERSION}" LANGUAGES C CXX)

# The VM and bundled backends must build without modern C/C++ language modes.
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(FVM_PLAYER_HOST_SHARED "Build the optional player host as a shared module" OFF)
if(ANDROID OR FVM_PLAYER_HOST_SHARED)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -pedantic-errors
        $<$<COMPILE_LANGUAGE:C>:-Werror=implicit-function-declaration>)
endif()

option(FVM_BUILD_TESTS "Build regression tests" ON)
option(FVM_BUILD_EXAMPLES "Build embedding and extension examples" ON)
option(FVM_BUILD_REFERENCE_RUNNER "Build the SWF action/root-timeline trace comparison runner" OFF)
include(cmake/BuildDefinitions.cmake)
option(FVM_ENABLE_RENDER "Require a raster backend" OFF)
if(FVM_ENABLE_RENDER AND NOT FVM_ENABLE_AGG AND NOT FVM_ENABLE_CAIRO)
    message(FATAL_ERROR "FVM_ENABLE_RENDER requires GRAPHICS_AGG or GRAPHICS_CAIRO in DEFS.txt")
endif()

file(GLOB_RECURSE FVM_CORE_SOURCES src/core/*.cpp src/gc/*.cpp src/capi/*.cpp src/capi/*.c
                                                                  src/avm1/*.cpp src/swf/*.cpp src/standard/*.cpp src/jit/*.cpp
                                                                  src/multimedia/*.cpp)
list(REMOVE_ITEM FVM_CORE_SOURCES ${PROJECT_SOURCE_DIR}/src/capi/sqlite_c.cpp)
include(cmake/ProtocolSources.cmake)
add_library(flashvm_srecord STATIC ${FVM_PROTOCOL_SOURCES})
target_include_directories(flashvm_srecord PUBLIC ${PROJECT_SOURCE_DIR}/include)
add_library(flashvm STATIC ${FVM_PROTOCOL_SOURCES} ${FVM_CORE_SOURCES} src/render/raster_c.cpp
    src/render/display_blend.cpp src/render/display_filter_pixels.cpp src/render/display_filter_adjust.cpp
    src/render/display_filter_shade.cpp
    src/render/displacement.cpp
    src/render/raster_blit.c src/render/movie_raster.cpp src/render/movie_raster_text.cpp src/render/movie_raster_deferred.cpp
    src/render/movie_raster_cache.cpp
    ports/code_port.c ports/mac/code_arm64.cpp ports/file_port.c ports/${FVM_PORT}/filesystem.c ports/network/resolver.c ports/calendar_port.c ports/${FVM_PORT}/clock.c ports/${FVM_PORT}/monotonic.c ports/${FVM_PORT}/thread.c ports/${FVM_PORT}/channel_sync.c
    external/mini_regex/mini_regex.c)
target_include_directories(flashvm PUBLIC ${PROJECT_SOURCE_DIR}/include ${FVM_GENERATED_INCLUDE}
    PRIVATE ${PROJECT_SOURCE_DIR}/ports ${PROJECT_SOURCE_DIR}/external/mini_regex)
target_compile_definitions(flashvm PUBLIC ${FVM_BUILD_KEYS})
# Core SWF MP3 does not depend on the optional multimedia SDK or a system decoder.
add_library(fvm_minimp3 STATIC external/minimp3/decoder.cpp)
target_link_libraries(flashvm PUBLIC fvm_minimp3)
option(FVM_ENABLE_MACOS_ARM64_JIT "Opt in to macOS 11.4+ ARM64 MAP_JIT callback publication" OFF)
if(FVM_ENABLE_MACOS_ARM64_JIT)
    if(NOT APPLE OR NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        message(FATAL_ERROR "FVM_ENABLE_MACOS_ARM64_JIT requires a desktop macOS toolchain")
    endif()
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS "11.4")
        message(FATAL_ERROR "macOS ARM64 JIT callback publication requires deployment target 11.4+")
    endif()
    target_compile_definitions(flashvm PUBLIC FVM_ENABLE_MACOS_ARM64_JIT=1)
endif()

# Optional host SDK: default core builds retain explicit UNSUPPORTED SDL audio stubs.
option(FVM_ENABLE_SDL_AUDIO "Enable the real SDL2 copied-PCM output queue bridge" OFF)
if(FVM_ENABLE_SDL_AUDIO)
    find_package(SDL2 2.0.9 CONFIG REQUIRED)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_SDL_AUDIO=1)
    target_link_libraries(flashvm PUBLIC SDL2::SDL2)
endif()

if(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(flashvm PUBLIC Threads::Threads m)
endif()
if(FVM_ENABLE_RENDER_JOBS)
    target_sources(flashvm PRIVATE src/render/render_jobs.c src/render/render_queue.c)
endif()
if(FVM_ENABLE_OS_PORTS)
    target_sources(flashvm PRIVATE ports/${FVM_PORT}/input.c ports/${FVM_PORT}/network.c ports/network/socket.c)
    if(FVM_PORT STREQUAL "linux")
        target_sources(flashvm PRIVATE ports/linux/local_ipc.c)
    endif()
    if(WIN32)
        target_link_libraries(flashvm PUBLIC ws2_32)
    elseif(ANDROID)
        target_link_libraries(flashvm PUBLIC android)
    elseif(APPLE)
        find_library(FVM_APPLICATION_SERVICES ApplicationServices)
        if(NOT FVM_APPLICATION_SERVICES)
            message(FATAL_ERROR "ApplicationServices is required by the macOS input port")
        endif()
        target_link_libraries(flashvm PUBLIC ${FVM_APPLICATION_SERVICES})
    endif()
endif()

# Native multimedia input wrappers are available independently of FFmpeg/OS_PORTS.
if(WIN32)
    target_link_libraries(flashvm PUBLIC user32 ole32 sapi uuid)
elseif(ANDROID)
    target_link_libraries(flashvm PUBLIC android)
elseif(APPLE)
    find_library(FVM_MULTIMEDIA_APPLICATION_SERVICES ApplicationServices)
    if(NOT FVM_MULTIMEDIA_APPLICATION_SERVICES)
        message(FATAL_ERROR "Multimedia input requires ApplicationServices on macOS")
    endif()
    target_link_libraries(flashvm PUBLIC ${FVM_MULTIMEDIA_APPLICATION_SERVICES})
endif()
if(APPLE)
    option(FVM_ENABLE_MACOS_STT "Build macOS 10.15+ Speech/AVFoundation recognition adapter" ON)
    if(FVM_ENABLE_MACOS_STT)
        if(CMAKE_VERSION VERSION_LESS 3.16)
            message(FATAL_ERROR "macOS STT requires CMake 3.16+ Objective-C++ support; or disable FVM_ENABLE_MACOS_STT")
        endif()
        if(CMAKE_OSX_DEPLOYMENT_TARGET AND CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS 10.15)
            message(FATAL_ERROR "macOS STT requires deployment target 10.15+; or disable FVM_ENABLE_MACOS_STT")
        endif()
        enable_language(OBJCXX)
        set(CMAKE_OBJCXX_STANDARD 98)
        set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
        set(CMAKE_OBJCXX_EXTENSIONS OFF)
        find_library(FVM_SPEECH_FRAMEWORK Speech)
        find_library(FVM_AVFOUNDATION_FRAMEWORK AVFoundation)
        find_library(FVM_FOUNDATION_FRAMEWORK Foundation)
        if(NOT FVM_SPEECH_FRAMEWORK OR NOT FVM_AVFOUNDATION_FRAMEWORK OR NOT FVM_FOUNDATION_FRAMEWORK)
            message(FATAL_ERROR "macOS STT requires Speech, AVFoundation and Foundation (10.15+ SDK); or disable FVM_ENABLE_MACOS_STT")
        endif()
        set(FVM_MACOS_STT_SOURCES src/multimedia/speech/stt/macos_service.mm
            src/multimedia/speech/stt/macos_open.mm src/multimedia/speech/stt/macos_poll.mm
            src/multimedia/speech/stt/macos_close.mm)
        # Use the actual Objective-C++ frontend while retaining C++98 for the C++ portion.
        set_source_files_properties(${FVM_MACOS_STT_SOURCES} PROPERTIES LANGUAGE OBJCXX
            COMPILE_FLAGS "-fblocks -fno-objc-arc")
        target_sources(flashvm PRIVATE ${FVM_MACOS_STT_SOURCES})
        target_compile_definitions(flashvm PRIVATE FVM_HAS_MACOS_STT=1)
        target_link_libraries(flashvm PUBLIC ${FVM_SPEECH_FRAMEWORK}
            ${FVM_AVFOUNDATION_FRAMEWORK} ${FVM_FOUNDATION_FRAMEWORK})
    endif()
endif()
option(FVM_ENABLE_LINUX_AUDIO "Build real Linux PCM output with a supplied static ALSA SDK" OFF)
if(FVM_ENABLE_LINUX_AUDIO)
    add_subdirectory(external/audio)
    target_link_libraries(flashvm PUBLIC fvm_linux_audio)
    target_compile_definitions(flashvm PRIVATE FVM_HAS_LINUX_ALSA_AUDIO=1)
endif()
option(FVM_ENABLE_LINUX_STT "Build real Linux ALSA/Vosk speech recognition with supplied static SDKs" OFF)
if(FVM_ENABLE_LINUX_STT)
    add_subdirectory(external/speech)
    target_include_directories(flashvm SYSTEM PRIVATE "${FVM_VOSK_ROOT}/include" "${FVM_ALSA_ROOT}/include")
    target_compile_definitions(flashvm PRIVATE FVM_HAS_LINUX_STT=1)
    target_link_libraries(flashvm PUBLIC fvm_linux_stt)
endif()
if(FVM_ENABLE_MEDIA)
    add_subdirectory(external/ffmpeg)
    target_include_directories(flashvm SYSTEM PRIVATE "${FVM_FFMPEG_ROOT}/include")
    target_link_libraries(flashvm PUBLIC fvm_ffmpeg)
endif()

# Compile real pinned dependency sources; no downloads during configuration.
set(FVM_ZLIB_DIR ${PROJECT_SOURCE_DIR}/external/zlib/upstream)
add_library(fvm_zlib STATIC
    ${FVM_ZLIB_DIR}/adler32.c ${FVM_ZLIB_DIR}/crc32.c
    ${FVM_ZLIB_DIR}/deflate.c ${FVM_ZLIB_DIR}/trees.c
    ${FVM_ZLIB_DIR}/inflate.c ${FVM_ZLIB_DIR}/inftrees.c
    ${FVM_ZLIB_DIR}/inffast.c ${FVM_ZLIB_DIR}/zutil.c
    ${FVM_ZLIB_DIR}/compress.c ${FVM_ZLIB_DIR}/uncompr.c)
target_include_directories(fvm_zlib PUBLIC ${FVM_ZLIB_DIR})
# LLP64 Windows has 32-bit long: select zlib's supported 32-bit CRC braid in strict C89.
if(WIN32)
    target_compile_definitions(fvm_zlib PRIVATE Z_TESTW=4)
    # Modern MinGW limits.h exposes ULLONG_MAX even in C90 mode. Its expansion
    # inside unmodified upstream zutil.h triggers Clang's pedantic long-long
    # diagnostic. Keep this compatibility exception on zlib alone: first-party
    # C89/C++98 targets retain all strict language checks.
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(fvm_zlib PRIVATE -Wno-long-long)
    endif()
endif()
target_link_libraries(flashvm PUBLIC fvm_zlib)
if(FVM_ENABLE_AGG)
    file(GLOB FVM_AGG_SOURCES external/agg/upstream/src/*.cpp)
    add_library(fvm_agg STATIC ${FVM_AGG_SOURCES})
    target_include_directories(fvm_agg PUBLIC ${PROJECT_SOURCE_DIR}/external/agg/upstream/include)
    if(FVM_ENABLE_FONTS)
        target_sources(fvm_agg PRIVATE external/agg/upstream/font_freetype/agg_font_freetype.cpp)
        target_include_directories(fvm_agg PUBLIC ${PROJECT_SOURCE_DIR}/external/agg/upstream/font_freetype)
        target_link_libraries(fvm_agg PUBLIC fvm_freetype)
    endif()
    target_link_libraries(flashvm PUBLIC fvm_agg)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_AGG=1)
endif()
# Font libraries are pinned, static and available to native extension clients.
if(FVM_ENABLE_FONTS)
    add_subdirectory(external/freetype)
    add_subdirectory(external/harfbuzz)
    add_subdirectory(external/libunibreak)
    add_subdirectory(external/fribidi)
    target_link_libraries(flashvm PUBLIC fvm_harfbuzz fvm_unibreak fvm_fribidi)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_FONTS=1)
endif()
# Image libraries are public dependencies: project/extension sources can use
# their headers/APIs through the flashvm target without external installations.
if(FVM_ENABLE_IMAGE_CODECS)
    add_subdirectory(external/libpng)
    add_subdirectory(external/giflib)
    add_subdirectory(external/libjpeg)
    add_subdirectory(external/nanosvg)
    target_link_libraries(flashvm PUBLIC fvm_png fvm_gif fvm_jpeg fvm_nanosvg)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_IMAGE_CODECS=1)
endif()
# Cairo is also the SVG writer in AGG/headless builds. The rasterizer choice
# remains independent: only GRAPHICS_CAIRO enables FVM_HAS_CAIRO.
if(FVM_ENABLE_CAIRO OR FVM_ENABLE_IMAGE_CODECS)
    add_subdirectory(external/pixman)
    add_subdirectory(external/cairo)
    target_link_libraries(flashvm PUBLIC fvm_cairo)
endif()
if(FVM_ENABLE_CAIRO)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_CAIRO=1)
endif()
if(FVM_ENABLE_SQLITE)
    add_subdirectory(external/sqlite)
    target_sources(flashvm PRIVATE src/capi/sqlite_c.cpp)
    target_link_libraries(flashvm PUBLIC fvm_sqlite)
    target_compile_definitions(flashvm PUBLIC FVM_HAS_SQLITE=1)
endif()

# A host BUILD_SHARED_LIBS setting must never change bundled dependencies to DLLs.
foreach(dependency flashvm fvm_zlib fvm_agg fvm_png fvm_gif fvm_jpeg fvm_nanosvg
                                      fvm_cairo fvm_pixman fvm_sqlite fvm_freetype fvm_harfbuzz
                                      fvm_unibreak fvm_fribidi)
    if(TARGET ${dependency})
        get_target_property(dependency_type ${dependency} TYPE)
        if(NOT dependency_type STREQUAL "STATIC_LIBRARY")
            message(FATAL_ERROR "Bundled target ${dependency} must be static")
        endif()
    endif()
endforeach()

# Use one registration path so the CMake suite cannot silently omit new tests.
if(FVM_BUILD_TESTS)
    enable_testing()
endif()
include(cmake/StyxRpc.cmake)
include(cmake/tests/Programs.cmake)
include(cmake/tests/Processes.cmake)
include(cmake/tests/Protocol.cmake)
