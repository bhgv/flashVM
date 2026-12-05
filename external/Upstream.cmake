# Copyright (c) 2026 bhgv
# EN: Isolate upstream builds from the C89/C++98 switches of VM sources.
# RU: Отделять сборку сторонних библиотек от флагов C89/C++98 ядра VM.
set_property(DIRECTORY PROPERTY COMPILE_OPTIONS "")
unset(CMAKE_C_STANDARD)
unset(CMAKE_C_STANDARD_REQUIRED)
unset(CMAKE_C_EXTENSIONS)
unset(CMAKE_CXX_STANDARD)
unset(CMAKE_CXX_STANDARD_REQUIRED)
unset(CMAKE_CXX_EXTENSIONS)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
set(BUILD_SHARED_LIBS OFF)

# Most dependencies are initialized as submodules. An entry point may supply
# an already resolved, verified source directory.
set(fvm_upstream_check "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
if(DEFINED fvm_upstream_root)
    set(fvm_upstream_check "${fvm_upstream_root}")
endif()
if(NOT EXISTS "${fvm_upstream_check}/${fvm_upstream_file}")
    message(FATAL_ERROR "Missing sources in ${fvm_upstream_check}. Run git submodule update --init --recursive from the repository root.")
endif()
unset(fvm_upstream_check)
