# Copyright (c) 2026 bhgv
# EN: Build libarchive with ZIP, TAR, gzip and ISO9660 decoders.
# RU: Собирать libarchive с чтением ZIP, TAR, gzip и ISO9660.
cmake_minimum_required(VERSION 3.10)
include(../cmake/ResolveSources.cmake)
# libarchive v3.8.11, matching the upstream gitlink.
set(revision "03036ffa409a2aa1c5bbad35be2202641a040fda")
fvm_resolve_sources(archive_source "libarchive-${revision}"
    "https://codeload.github.com/libarchive/libarchive/tar.gz/${revision}"
    "87d05df74305b7f16b784852e49f434e09ce2b3bb29423461f717fc988742a78")
set(fvm_upstream_file CMakeLists.txt)
set(fvm_upstream_root "${archive_source}")
include(../Upstream.cmake)
unset(fvm_upstream_root)
configure_file("${archive_source}/COPYING" "${CMAKE_CURRENT_BINARY_DIR}/COPYING" COPYONLY)
# Link the feature probes to distinguish a missing API from a declaration.
set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
foreach(feature ZLIB OPENSSL MD LIBB2 LZ4 LZMA ZSTD BZip2 LIBXML2 BSDXML EXPAT
        PCREPOSIX PCRE2POSIX TAR CPIO CAT UNZIP XATTR ACL TEST INSTALL)
    set(ENABLE_${feature} OFF)
    if(CMAKE_VERSION VERSION_LESS 3.13)
        set(ENABLE_${feature} OFF CACHE BOOL "Bundled libarchive build option" FORCE)
    endif()
endforeach()
if(CMAKE_VERSION VERSION_LESS 3.13)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Bundled libarchive build option" FORCE)
endif()
if(CMAKE_VERSION VERSION_LESS 3.17)
    include(LegacyCMake.cmake)
    fvm_libarchive_legacy_sources("${archive_source}" archive_source)
endif()
add_subdirectory("${archive_source}" upstream EXCLUDE_FROM_ALL)
# Upstream's system zlib probe runs before the in-tree zlib archive exists.
# Use the same config macros with our pinned, linked target.
target_compile_definitions(archive_static PUBLIC LIBARCHIVE_STATIC PRIVATE HAVE_LIBZ=1 HAVE_ZLIB_H=1)
if(POLICY CMP0079)
    cmake_policy(SET CMP0079 NEW)
    target_link_libraries(archive_static ZLIB::ZLIB)
else()
    # CMake 3.10 cannot call target_link_libraries from the parent directory.
    set_property(TARGET archive_static APPEND PROPERTY LINK_LIBRARIES ZLIB::ZLIB)
    set_property(TARGET archive_static APPEND PROPERTY INTERFACE_LINK_LIBRARIES "$<LINK_ONLY:ZLIB::ZLIB>")
endif()
