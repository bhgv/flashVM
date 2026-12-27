# Copyright (c) 2026 bhgv
# EN: Admit vendored bgfx C99 headers under CMake 3.10, without a GPU build.
# RU: Проверить включённый C99 API bgfx в CMake 3.10, без сборки GPU.
cmake_minimum_required(VERSION 3.10)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(FlashVMGraphicsSources LANGUAGES C)
endif()

# EN: The optional admission target never searches for installed graphics SDKs.
# RU: Необязательная цель не ищет установленные графические SDK.
include(BgfxSources.cmake)
fvm_check_bgfx_sources()

add_library(fvm_graphics_bgfx_c_api_check OBJECT tests/bgfx_c99_compile.c)
set_target_properties(fvm_graphics_bgfx_c_api_check PROPERTIES
    C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_include_directories(fvm_graphics_bgfx_c_api_check SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx/upstream/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bx/upstream/include")
message(STATUS "Vendored bgfx C99 compile check enabled (no linked library, no GPU)")

# EN: Explicit opt-in; C++ compiler is needed only for actual provider sources.
# RU: Только по запросу; C++ нужен лишь при сборке реализации провайдера.
option(FVM_BUILD_BGFX_CORE "Build the vendored bgfx Noop linkage profile" OFF)
if(FVM_BUILD_BGFX_CORE)
    enable_language(CXX)
    include(BgfxRuntime.cmake)
    fvm_add_bgfx_core()
endif()
