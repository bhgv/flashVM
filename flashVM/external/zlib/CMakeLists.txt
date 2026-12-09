# Copyright (c) 2026 bhgv
# EN: Shared static zlib build for the VM, native tools and volume readers.
# RU: Общая статическая zlib для VM, нативных инструментов и томов.
set(CMAKE_C_STANDARD 90)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# Compile real pinned dependency sources; no downloads during configuration.
set(FVM_ZLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
add_library(fvm_zlib_objects OBJECT
    ${FVM_ZLIB_DIR}/adler32.c ${FVM_ZLIB_DIR}/crc32.c
    ${FVM_ZLIB_DIR}/deflate.c ${FVM_ZLIB_DIR}/trees.c
    ${FVM_ZLIB_DIR}/inflate.c ${FVM_ZLIB_DIR}/inftrees.c
    ${FVM_ZLIB_DIR}/inffast.c ${FVM_ZLIB_DIR}/zutil.c
    ${FVM_ZLIB_DIR}/compress.c ${FVM_ZLIB_DIR}/uncompr.c)
target_include_directories(fvm_zlib_objects PRIVATE ${FVM_ZLIB_DIR})
# Windows LLP64 and Linux ILP32 have 32-bit long. Select zlib's 32-bit CRC braid.
if(WIN32 OR CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_definitions(fvm_zlib_objects PRIVATE Z_TESTW=4)
    # Modern MinGW and Linux limits.h can expose ULLONG_MAX in C90 mode. Its expansion
    # inside unmodified upstream zutil.h triggers Clang's pedantic long-long
    # diagnostic. Keep this compatibility exception on zlib alone: first-party
    # C89/C++98 targets retain all strict language checks.
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(fvm_zlib_objects PRIVATE -Wno-long-long)
    endif()
endif()
add_library(fvm_zlib STATIC $<TARGET_OBJECTS:fvm_zlib_objects>)
target_include_directories(fvm_zlib PUBLIC "${FVM_ZLIB_DIR}")
# Preserve the archive path expected by existing manually linked SDK clients.
if(NOT CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
    set_target_properties(fvm_zlib PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
add_library(ZLIB::ZLIB ALIAS fvm_zlib)
