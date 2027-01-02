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
option(FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS "Compile verified AVM2 numeric loops to native registers" ON)
include(cmake/BuildDefinitions.cmake)
include(../external/Dependencies.cmake)
# EN: Optional compile-only C99 admission; never link bgfx into the VM here.
# RU: Необязательная проверка C99; bgfx здесь не линкуется с VM.
option(FVM_BUILD_BGFX_C_API_CHECK "Compile the vendored bgfx C99 header probe" OFF)
option(FVM_BUILD_BGFX_CORE "Build optional vendored bgfx core (Noop linkage profile)" OFF)
if(FVM_BUILD_BGFX_C_API_CHECK OR FVM_BUILD_BGFX_CORE)
    fvm_add_external(graphics fvm_graphics_bgfx_c_api_check)
endif()
# EN: Model exchange is enabled for full builds; independent switches retain tiny profiles.
# RU: Обмен моделями включён в полную сборку; отдельные ключи сохраняют малые профили.
option(FVM_BUILD_MODELIO "Build the independent C model exchange library" ON)
option(FVM_BUILD_OCCT_CAD "Build the optional bundled exact CAD native module" OFF)
option(FVM_BUILD_STEPCODE "Build the vendored STEPcode exchange profiles" ON)
if(FVM_BUILD_STEPCODE)
    fvm_add_external(stepcode fvm_stepcode_runtime)
    if(TARGET fvm_stepcode_checks)
        # EXCLUDE_FROM_ALL keeps the dependency lean, but root CTest visits
        # its enabled tests. Build the test executables in normal test builds.
        add_custom_target(fvm_stepcode_default_checks ALL)
        add_dependencies(fvm_stepcode_default_checks fvm_stepcode_checks)
    endif()
endif()
if(FVM_BUILD_MODELIO)
    add_subdirectory(../common/modelio bundled/modelio)
endif()
option(FVM_ENABLE_RENDER "Require a raster backend" OFF)
if(FVM_ENABLE_RENDER AND NOT FVM_ENABLE_AGG AND NOT FVM_ENABLE_CAIRO)
    message(FATAL_ERROR "FVM_ENABLE_RENDER requires GRAPHICS_AGG or GRAPHICS_CAIRO in DEFS.txt")
endif()

file(GLOB_RECURSE FVM_CORE_SOURCES src/core/*.cpp src/core/*.c src/gc/*.cpp src/capi/*.cpp src/capi/*.c
                                                                  src/avm1/*.cpp src/avm2/*.cpp src/swf/*.cpp src/standard/*.cpp src/jit/*.cpp
                                                                  src/multimedia/*.cpp)
list(REMOVE_ITEM FVM_CORE_SOURCES ${PROJECT_SOURCE_DIR}/src/capi/sqlite_c.cpp)
# EN: GL entry points come from the runtime driver, declarations from our bgfx tree.
# RU: Адреса GL предоставляет драйвер, объявления взяты из дерева bgfx.
option(FVM_ENABLE_STAGE3D_GLES "Probe EGL and GLES 3 dynamically for Stage3D" ON)
set(FVM_GL_HEADERS "${PROJECT_SOURCE_DIR}/../external/graphics/bgfx/upstream/3rdparty/khronos")
set(FVM_STAGE3D_GL_AVAILABLE OFF)
if(FVM_ENABLE_STAGE3D_GLES AND (WIN32 OR ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
   AND EXISTS "${FVM_GL_HEADERS}/EGL/egl.h" AND EXISTS "${FVM_GL_HEADERS}/GLES3/gl3.h")
    set(FVM_STAGE3D_GL_AVAILABLE ON)
    list(APPEND FVM_CORE_SOURCES ports/gles/egl_runtime.cpp ports/gles/egl_dispatch.cpp ports/gles/egl_probe.cpp ports/gles/egl_shared.cpp)
    set_source_files_properties(src/capi/graphics_acceleration.cpp src/capi/model_texture.cpp PROPERTIES COMPILE_DEFINITIONS FVM_STAGE3D_GLES)
else()
    list(FILTER FVM_CORE_SOURCES EXCLUDE REGEX "/src/capi/gles/")
endif()
message(STATUS "FlashVM Stage3D EGL/GLES 3 runtime probe: ${FVM_STAGE3D_GL_AVAILABLE}")
include(cmake/ProtocolSources.cmake)
add_library(flashvm_srecord STATIC ${FVM_PROTOCOL_SOURCES})
target_include_directories(flashvm_srecord PUBLIC ${PROJECT_SOURCE_DIR}/include)
add_library(flashvm STATIC ${FVM_PROTOCOL_SOURCES} ${FVM_CORE_SOURCES} src/standard/connection/flv_avc.c src/render/raster_c.cpp
    src/render/display_blend.cpp src/render/display_filter_pixels.cpp src/render/display_filter_adjust.cpp
    src/render/display_filter_shade.cpp src/render/display_filter_shader.cpp
    src/render/displacement.cpp
    src/capi/program_syntax.c src/render/raster_blit.c src/render/movie_raster.cpp src/render/movie_raster_text.cpp src/render/movie_raster_deferred.cpp
    src/render/movie_raster_cache.cpp src/render/movie_layer_scene.cpp src/render/movie_preview_layers.cpp src/render/redraw_outline.cpp
    ports/compute_detect.cpp ports/compute_fft.cpp ports/compute_copy.cpp ports/compute_copy_select.cpp
    ports/compute_opencl.cpp ports/compute_opencl_api.cpp
    ports/code_port.c ports/mac/code_arm64.cpp ports/file_port.c ports/${FVM_PORT}/filesystem.c ports/network/resolver.c ports/calendar_port.c ports/${FVM_PORT}/clock.c ports/${FVM_PORT}/monotonic.c ports/${FVM_PORT}/thread.c ports/${FVM_PORT}/channel_sync.c
    external/mini_regex/mini_regex.c)
if(FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS)
    target_compile_definitions(flashvm PRIVATE FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS=1)
endif()
target_include_directories(flashvm PUBLIC ${PROJECT_SOURCE_DIR}/include ${FVM_GENERATED_INCLUDE}
    PRIVATE ${PROJECT_SOURCE_DIR}/ports ${PROJECT_SOURCE_DIR}/external/mini_regex)
target_compile_definitions(flashvm PUBLIC ${FVM_BUILD_KEYS})
if(FVM_STAGE3D_GL_AVAILABLE)
    target_include_directories(flashvm SYSTEM PRIVATE "${FVM_GL_HEADERS}")
endif()
# EN: Trusted local native module loader is independent of the OpenCL probe.
# RU: Локальный загрузчик нативных модулей не зависит от проверки OpenCL.
if(UNIX AND CMAKE_DL_LIBS)
    target_link_libraries(flashvm PUBLIC ${CMAKE_DL_LIBS})
endif()
if(FVM_BUILD_MODELIO)
    set_source_files_properties(src/capi/model_preview.cpp tests/model_preview_glb.cpp
        PROPERTIES COMPILE_DEFINITIONS FVM_MODEL_PREVIEW_MODELIO)
    target_link_libraries(flashvm PUBLIC modelio)
endif()
if(FVM_BUILD_MODELIO AND FVM_BUILD_STEPCODE AND TARGET modelio_step)
    target_link_libraries(flashvm PUBLIC modelio_step)
elseif(FVM_BUILD_STEPCODE)
    target_link_libraries(flashvm PUBLIC fvm_stepcode)
endif()

# OpenCL is dynamically loaded; only the headers are needed to compile the
# optional probe. Missing SDK/loader/GPU never disables CPU execution.
option(FVM_ENABLE_OPENCL_COMPUTE "Probe system OpenCL FP64 GPU/accelerator at runtime" ON)
if(FVM_ENABLE_OPENCL_COMPUTE)
    # EN: Prefer the checked-in core declarations, even with a cross-toolchain
    # sysroot. An explicit SDK path remains supported.
    # RU: По умолчанию встроенные объявления, даже при кросс-сборке;
    # отдельно заданный путь к SDK сохраняется.
    if(NOT FVM_OPENCL_HEADERS AND EXISTS "${PROJECT_SOURCE_DIR}/external/opencl/upstream/CL/cl.h")
        set(FVM_OPENCL_HEADERS "${PROJECT_SOURCE_DIR}/external/opencl/upstream" CACHE PATH
            "Path to Khronos OpenCL core headers" FORCE)
    endif()
    find_path(FVM_OPENCL_HEADERS CL/cl.h)
    if(EXISTS "${FVM_OPENCL_HEADERS}/CL/cl.h" AND
       EXISTS "${FVM_OPENCL_HEADERS}/CL/cl_platform.h" AND
       EXISTS "${FVM_OPENCL_HEADERS}/CL/cl_version.h")
        target_include_directories(flashvm SYSTEM PRIVATE ${FVM_OPENCL_HEADERS})
        set_source_files_properties(ports/compute_opencl.cpp ports/compute_opencl_api.cpp
            PROPERTIES COMPILE_DEFINITIONS FVM_COMPUTE_OPENCL=1)
        if(CMAKE_DL_LIBS)
            target_link_libraries(flashvm PUBLIC ${CMAKE_DL_LIBS})
        endif()
        message(STATUS "FlashVM optional runtime OpenCL probe enabled")
    else()
        message(STATUS "OpenCL headers unavailable; CPU compute fallback")
    endif()
endif()

# Core SWF MP3 does not depend on the optional multimedia SDK or a system decoder.
add_library(fvm_minimp3 STATIC external/minimp3/decoder.cpp)
target_link_libraries(flashvm PUBLIC fvm_minimp3)
add_subdirectory(external/pcre2)
target_sources(flashvm PRIVATE $<TARGET_OBJECTS:fvm_pcre2>)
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
        if(CMAKE_OSX_DEPLOYMENT_TARGET AND CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS 10.15)
            message(FATAL_ERROR "macOS STT requires deployment target 10.15+; or disable FVM_ENABLE_MACOS_STT")
        endif()
        find_library(FVM_SPEECH_FRAMEWORK Speech)
        find_library(FVM_AVFOUNDATION_FRAMEWORK AVFoundation)
        find_library(FVM_FOUNDATION_FRAMEWORK Foundation)
        if(NOT FVM_SPEECH_FRAMEWORK OR NOT FVM_AVFOUNDATION_FRAMEWORK OR NOT FVM_FOUNDATION_FRAMEWORK)
            message(FATAL_ERROR "macOS STT requires Speech, AVFoundation and Foundation (10.15+ SDK); or disable FVM_ENABLE_MACOS_STT")
        endif()
        set(FVM_MACOS_STT_SOURCES src/multimedia/speech/stt/macos_service.mm
            src/multimedia/speech/stt/macos_open.mm src/multimedia/speech/stt/macos_poll.mm
            src/multimedia/speech/stt/macos_close.mm)
        # EN: CMake 3.10 recognizes the Clang compiler, not the OBJCXX language.
        # Select the actual Objective-C++ frontend just for these sources.
        # RU: CMake 3.10 знает компилятор Clang, но не язык OBJCXX.
        # Выбрать настоящий Objective-C++ только для этих исходников.
        if(CMAKE_VERSION VERSION_LESS 3.16)
            if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
                message(FATAL_ERROR "macOS STT on old CMake requires Apple Clang Objective-C++")
            endif()
            set_source_files_properties(${FVM_MACOS_STT_SOURCES} PROPERTIES LANGUAGE CXX
                COMPILE_FLAGS "-x objective-c++ -fblocks -fno-objc-arc")
        else()
            enable_language(OBJC OBJCXX)
            set(CMAKE_OBJCXX_STANDARD 98)
            set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
            set(CMAKE_OBJCXX_EXTENSIONS OFF)
            set_source_files_properties(${FVM_MACOS_STT_SOURCES} PROPERTIES LANGUAGE OBJCXX
                COMPILE_FLAGS "-fblocks -fno-objc-arc")
        endif()
        target_sources(flashvm PRIVATE ${FVM_MACOS_STT_SOURCES})
        target_compile_definitions(flashvm PRIVATE FVM_HAS_MACOS_STT=1)
        target_link_libraries(flashvm PUBLIC ${FVM_SPEECH_FRAMEWORK}
            ${FVM_AVFOUNDATION_FRAMEWORK} ${FVM_FOUNDATION_FRAMEWORK})
    endif()
endif()
# Add SDL only after the parent has initialized the macOS Objective-C compilers.
# Optional host SDK: default core builds retain explicit UNSUPPORTED SDL audio stubs.
option(FVM_ENABLE_SDL_AUDIO "Enable the real SDL2 copied-PCM output queue bridge" OFF)
if(FVM_ENABLE_SDL_AUDIO)
    fvm_add_sdl2()
    target_compile_definitions(flashvm PUBLIC FVM_HAS_SDL_AUDIO=1)
    target_link_libraries(flashvm PUBLIC SDL2::SDL2)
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
fvm_add_zlib()
if(FVM_ENABLE_MEDIA)
    add_subdirectory(external/ffmpeg)
    target_link_libraries(flashvm PUBLIC fvm_ffmpeg)
    if(TARGET fvm_ffmpeg_sdk)
        add_dependencies(flashvm fvm_ffmpeg_sdk)
    endif()
endif()
target_link_libraries(flashvm PUBLIC fvm_zlib)
# EN: Keep the decoder objects inside the existing VM archive.
# RU: Сохранить объекты декодера в существующем архиве VM.
add_subdirectory(external/lzma)
target_sources(flashvm PRIVATE $<TARGET_OBJECTS:fvm_lzma_objects>)
if(FVM_ENABLE_AGG)
    file(GLOB FVM_AGG_SOURCES external/agg/upstream/src/*.cpp)
    add_library(fvm_agg STATIC ${FVM_AGG_SOURCES})
    target_include_directories(fvm_agg PUBLIC ${PROJECT_SOURCE_DIR}/external/agg/upstream/include)
    include(external/agg/coverage.cmake)
    fvm_agg_coverage(fvm_agg "${PROJECT_SOURCE_DIR}/external/agg/upstream/include")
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
    fvm_add_sqlite()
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
include(cmake/GeneratedMovies.cmake)
include(cmake/StyxRpc.cmake)
include(cmake/tests/Programs.cmake)
include(cmake/tests/NativeModuleStack.cmake)
if(FVM_BUILD_OCCT_CAD)
    add_subdirectory(../external/occt bundled/occt)
    if(FVM_BUILD_TESTS)
        add_executable(fvm_cad_flange ../ide/as3/models/cad_flange.c)
    else()
        add_executable(fvm_cad_flange EXCLUDE_FROM_ALL ../ide/as3/models/cad_flange.c)
    endif()
    target_link_libraries(fvm_cad_flange PRIVATE flashvm)
    set_target_properties(fvm_cad_flange PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    add_dependencies(fvm_cad_flange fvm_cad)
    include(cmake/tests/CadModule.cmake)
endif()
include(cmake/tests/Processes.cmake)
include(cmake/tests/Protocol.cmake)
include(cmake/tests/Swf9Corpus.cmake)
include(cmake/tests/Swf9Reference.cmake)

# EN: Explicit diagnostic target, also available in a tests-off configuration.
# RU: Диагностика по запросу, доступна и без сборки тестов.
add_executable(flashvm_stage3d_probe EXCLUDE_FROM_ALL tools/stage3d_probe.c)
target_link_libraries(flashvm_stage3d_probe PRIVATE flashvm)
