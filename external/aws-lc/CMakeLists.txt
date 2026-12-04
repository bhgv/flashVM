# Copyright (c) 2026 bhgv
# EN: Build verified TLS from pinned AWS-LC sources.
# RU: Собирать TLS с проверкой сертификатов из закреплённых исходников AWS-LC.
cmake_minimum_required(VERSION 3.18)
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
add_subdirectory(upstream EXCLUDE_FROM_ALL)
target_include_directories(ssl SYSTEM INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/upstream/include")
add_library(OpenSSL::SSL ALIAS ssl)
add_library(OpenSSL::Crypto ALIAS crypto)
