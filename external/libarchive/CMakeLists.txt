# Copyright (c) 2026 bhgv
# EN: Build libarchive with ZIP, TAR, gzip and ISO9660 decoders.
# RU: Собирать libarchive с чтением ZIP, TAR, gzip и ISO9660.
cmake_minimum_required(VERSION 3.18)
set(fvm_upstream_file CMakeLists.txt)
include(../Upstream.cmake)
# Link the feature probes to distinguish a missing API from a declaration.
set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
foreach(feature ZLIB OPENSSL MD LIBB2 LZ4 LZMA ZSTD BZip2 LIBXML2 BSDXML EXPAT
        PCREPOSIX PCRE2POSIX TAR CPIO CAT UNZIP XATTR ACL TEST INSTALL)
    set(ENABLE_${feature} OFF)
endforeach()
add_subdirectory(upstream EXCLUDE_FROM_ALL)
# Upstream's system zlib probe runs before the in-tree zlib archive exists.
# Use the same config macros with our pinned, linked target.
target_compile_definitions(archive_static PUBLIC LIBARCHIVE_STATIC PRIVATE HAVE_LIBZ=1 HAVE_ZLIB_H=1)
target_link_libraries(archive_static ZLIB::ZLIB)
