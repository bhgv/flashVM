# Copyright (c) 2026 bhgv
# EN: Expose the source-built zlib to pinned upstream CMake recipes.
# RU: Передать собранную из исходников zlib конфигурациям сторонних библиотек.
get_target_property(ZLIB_INCLUDE_DIR fvm_zlib INTERFACE_INCLUDE_DIRECTORIES)
set(ZLIB_INCLUDE_DIRS "${ZLIB_INCLUDE_DIR}")
set(ZLIB_LIBRARIES "$<BUILD_INTERFACE:ZLIB::ZLIB>")
file(STRINGS "${ZLIB_INCLUDE_DIR}/zlib.h" zlib_version REGEX "^#define ZLIB_VERSION ")
string(REGEX REPLACE ".*\"([^\"]+)\".*" "\\1" ZLIB_VERSION_STRING "${zlib_version}")
set(ZLIB_VERSION "${ZLIB_VERSION_STRING}")
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(ZLIB REQUIRED_VARS ZLIB_LIBRARIES ZLIB_INCLUDE_DIR
    VERSION_VAR ZLIB_VERSION_STRING)
