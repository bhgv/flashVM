# Copyright (c) 2026 bhgv
# EN: Build the native host movie compiler from the workspace source SDKs.
# RU: Собрать нативный компилятор роликов из исходных SDK рабочего дерева.
cmake_minimum_required(VERSION 3.10)
project(native_as3_movie LANGUAGES C)
option(BUILD_TESTING "Build SDK tests alongside the native tool" OFF)
get_filename_component(workspace "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(COCOR_C_TARGET native_as3_cocor)
add_subdirectory("${workspace}/tools/coco-r-C" cocor EXCLUDE_FROM_ALL)
set(COCOR_ROOT "${workspace}/tools/coco-r-C/upstream" CACHE PATH "Native Coco/R source frames")
set(FIR_COCOR_TARGET native_as3_cocor)
set(FIR_BUILD_SYNTAX_FRONTEND OFF CACHE BOOL "The movie compiler uses the AS3 source frontend")
add_subdirectory("${workspace}/fir/v1" fir EXCLUDE_FROM_ALL)
set(SWL_ENABLE_ZWS OFF CACHE BOOL "Only SWF 9 output is used by this host tool")
add_subdirectory("${workspace}/linker" linker EXCLUDE_FROM_ALL)
add_subdirectory("${workspace}/disVM/compiler" compiler EXCLUDE_FROM_ALL)
add_executable(native-as3-movie main.c)
set_target_properties(native-as3-movie PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>")
target_link_libraries(native-as3-movie PRIVATE disvm_compiler_engine)
