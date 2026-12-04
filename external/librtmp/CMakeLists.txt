# Copyright (c) 2026 bhgv
# EN: Build the plain RTMP session engine. The player supplies verified TLS.
# RU: Собирать движок RTMP. TLS с проверкой сертификатов предоставляет плеер.
cmake_minimum_required(VERSION 3.18)
set(fvm_upstream_file librtmp/rtmp.c)
include(../Upstream.cmake)
add_library(fvm_librtmp STATIC
    upstream/librtmp/amf.c upstream/librtmp/hashswf.c upstream/librtmp/log.c
    upstream/librtmp/parseurl.c upstream/librtmp/rtmp.c)
target_include_directories(fvm_librtmp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
# The define also controls the public RTMP_LNK layout read by the host.
target_compile_definitions(fvm_librtmp PUBLIC NO_CRYPTO PRIVATE RTMPDUMP_VERSION="v2.4")
