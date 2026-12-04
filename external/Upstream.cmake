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

# Submodules are initialized before configuration so CMake can run offline.
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/upstream/${fvm_upstream_file}")
    message(FATAL_ERROR "Missing sources in ${CMAKE_CURRENT_SOURCE_DIR}/upstream. Run git submodule update --init --recursive from the repository root.")
endif()
