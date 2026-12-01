# Copyright (c) 2026 bhgv
# EN: Build the Limbo frontend and its linked NC64 code generator.
# RU: Сборка фронтенда Limbo и компилятора NC64 с линковкой.
cmake_minimum_required(VERSION 3.10)
project(limbo_compiler VERSION 0.12.0 LANGUAGES C)
include(CTest)
add_subdirectory(frontend)

# Select in-tree sources in the complete workspace. Detached builds use SDK paths.
get_filename_component(workspace "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
if(EXISTS "${workspace}/build-workspace.sh" AND
   EXISTS "${workspace}/fir/v1/nc64/module.c" AND EXISTS "${workspace}/linker/nc64/link.c")
  if(NOT DEFINED LIMBO_FIR_NC64_ROOT)
    set(LIMBO_FIR_NC64_ROOT "${workspace}/fir/v1/nc64")
  endif()
  if(NOT DEFINED LIMBO_NC64_LINKER_ROOT)
    set(LIMBO_NC64_LINKER_ROOT "${workspace}/linker/nc64")
  endif()
  if(NOT DEFINED LIMBO_RETAINED_ROOT AND UNIX AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND
     EXISTS "${workspace}/tools/limbo-bootstrap/UPSTREAM.json")
    set(LIMBO_RETAINED_ROOT "${workspace}/tools/limbo-bootstrap")
  endif()
endif()
if(NOT TARGET swl_nc64)
  if(NOT LIMBO_FIR_NC64_ROOT AND NOT LIMBO_NC64_LINKER_ROOT AND NOT LIMBO_RETAINED_ROOT)
    message(STATUS "Limbo syntax and interface tools only. Supply the NC64 FIR and linker SDKs for limbo_dis.")
    return()
  endif()
  if(NOT EXISTS "${LIMBO_FIR_NC64_ROOT}/CMakeLists.txt" OR
     NOT EXISTS "${LIMBO_NC64_LINKER_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR "Provide LIMBO_FIR_NC64_ROOT and LIMBO_NC64_LINKER_ROOT for limbo_dis")
  endif()
  add_subdirectory("${LIMBO_FIR_NC64_ROOT}" fir-nc64 EXCLUDE_FROM_ALL)
  add_subdirectory("${LIMBO_NC64_LINKER_ROOT}" linker-nc64 EXCLUDE_FROM_ALL)
endif()
if(LIMBO_RETAINED_ROOT AND NOT TARGET limbo_retained)
  set(LIMBO_RETAINED_COMPILER ON)
  set(LIMBO_BOOTSTRAP_CELL_BYTES "8" CACHE STRING "Retained backend targets NC64" FORCE)
  add_subdirectory("${LIMBO_RETAINED_ROOT}" retained EXCLUDE_FROM_ALL)
endif()

# Executable module lowering uses the same owned Coco/R syntax frontend.
add_executable(limbo_dis
  dis/main.c dis/source.c dis/declarations.c dis/types.c dis/named_types.c dis/sign.c dis/linkage.c dis/literals.c
  dis/code.c dis/globals.c dis/channels.c dis/pick.c dis/pick_statement.c dis/case.c dis/arrays.c dis/alt.c dis/format.c dis/frame.c dis/operators.c dis/expressions.c dis/postfix.c dis/statements.c
  dis/write.c dis/symbols.c)
set_target_properties(limbo_dis PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_link_libraries(limbo_dis PRIVATE limbo_frontend swl_nc64 fir_nc64)
if(TARGET limbo_retained)
  target_link_libraries(limbo_dis PRIVATE limbo_retained)
  target_compile_definitions(limbo_dis PRIVATE LIMBO_RETAINED_COMPILER)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(limbo_dis PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
