# Copyright (c) 2026 bhgv
# EN: Build the portable volume libraries with a selected target SDK.
# RU: Собирать переносимые библиотеки томов выбранным целевым SDK.
cmake_minimum_required(VERSION 3.18)
project(FlashVMVolumeLibraries LANGUAGES C)
include(Dependencies.cmake)
fvm_add_zlib()
fvm_add_sqlite()
fvm_add_external(libarchive archive_static)
fvm_add_external(libgit2 libgit2package)
add_custom_target(flashvm_volume_libraries ALL
    DEPENDS archive_static libgit2package fvm_sqlite)
