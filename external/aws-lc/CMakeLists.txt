# Copyright (c) 2026 bhgv
# EN: Build verified TLS from pinned AWS-LC sources.
# RU: Собирать TLS с проверкой сертификатов из закреплённых исходников AWS-LC.
cmake_minimum_required(VERSION 3.10)
set(fvm_upstream_file CMakeLists.txt)
include(../Upstream.cmake)
set(BUILD_TESTING OFF)
set(BUILD_TOOL OFF)
set(DISABLE_GO ON)
set(DISABLE_PERL ON)
set(ENABLE_SOURCE_MODIFICATION OFF)
if(WIN32)
    set(OPENSSL_NO_ASM ON)
endif()
# EN: Before CMP0077, option() reads cache values instead of parent variables.
# RU: До CMP0077 option() читает кэш вместо переменных родительского каталога.
if(CMAKE_VERSION VERSION_LESS 3.13)
    foreach(option BUILD_SHARED_LIBS BUILD_TESTING BUILD_TOOL DISABLE_GO DISABLE_PERL ENABLE_SOURCE_MODIFICATION)
        set(${option} "${${option}}" CACHE BOOL "Bundled AWS-LC build option" FORCE)
    endforeach()
endif()
add_subdirectory(upstream EXCLUDE_FROM_ALL)
target_include_directories(ssl SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/upstream/include")
add_library(OpenSSL::SSL ALIAS ssl)
add_library(OpenSSL::Crypto ALIAS crypto)
