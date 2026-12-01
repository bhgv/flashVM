# Copyright (c) 2026 bhgv
# EN: Build the machine-level FIR records shared by the NC64 compiler and linker.
# RU: Сборка машинного представления FIR для компилятора и линкера NC64.
cmake_minimum_required(VERSION 3.10)
project(fir_nc64 LANGUAGES C)
add_library(fir_nc64_objects OBJECT module.c)
target_include_directories(fir_nc64_objects PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
set_target_properties(fir_nc64_objects PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO POSITION_INDEPENDENT_CODE ON)
add_library(fir_nc64 STATIC $<TARGET_OBJECTS:fir_nc64_objects>)
target_include_directories(fir_nc64 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../include")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fir_nc64_objects PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
