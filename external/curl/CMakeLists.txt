# Copyright (c) 2026 bhgv
# EN: Build HTTP and HTTPS transport with the platform or bundled TLS provider.
# RU: Собирать HTTP и HTTPS с системным TLS платформы или встроенным TLS.
cmake_minimum_required(VERSION 3.10)
set(fvm_upstream_file CMakeLists.txt)
include(../Upstream.cmake)
list(INSERT CMAKE_MODULE_PATH 0 "${FVM_EXTERNAL_ROOT}/cmake")
set(BUILD_STATIC_LIBS ON)
set(BUILD_CURL_EXE OFF)
set(BUILD_TESTING OFF)
set(BUILD_EXAMPLES OFF)
set(BUILD_LIBCURL_DOCS OFF)
set(ENABLE_CURL_MANUAL OFF)
set(CURL_DISABLE_INSTALL ON)
set(CURL_ENABLE_EXPORT_TARGET OFF)
set(CURL_USE_PKGCONFIG OFF)
set(CURL_USE_LIBPSL OFF)
set(CURL_DISABLE_LDAP ON)
set(CURL_DISABLE_LDAPS ON)
set(CURL_DISABLE_SSH ON)
set(CURL_DISABLE_TELNET ON)
set(CURL_USE_LIBSSH2 OFF)
set(CURL_USE_LIBSSH OFF)
set(USE_LIBIDN2 OFF)
set(USE_NGHTTP2 OFF)
set(CURL_BROTLI OFF)
set(CURL_ZSTD OFF)
set(CURL_ZLIB ON)
# EN: Object libraries cannot link to other targets on CMake 3.10.
# RU: В CMake 3.10 объектная библиотека не может линковаться с другими целями.
if(CMAKE_VERSION VERSION_LESS 3.12)
    set(SHARE_LIB_OBJECT OFF)
endif()
if(WIN32)
    set(CURL_USE_SCHANNEL ON)
    set(CURL_USE_OPENSSL OFF)
else()
    fvm_add_external(aws-lc OpenSSL::SSL)
    set(CURL_USE_OPENSSL ON)
    # The TLS headers come from the pinned source tree, before the library is built.
    set(HAVE_AWSLC ON)
    set(HAVE_DES_ECB_ENCRYPT ON)
    set(HAVE_SSL_SET0_WBIO ON)
    if(APPLE)
        set(USE_APPLE_SECTRUST ON)
    elseif(ANDROID)
        set(CURL_CA_PATH "/system/etc/security/cacerts" CACHE STRING "Android CA certificate directory")
    else()
        set(CURL_CA_FALLBACK ON CACHE BOOL "Use TLS default paths if no CA path was configured")
    endif()
endif()
# EN: Keep the pinned curl source and feature probes; adapt only its build
# description on old CMake. Never modify the submodule or select a system curl.
# RU: Сохранить закреплённый curl и проверки функций; на старом CMake менять
# только его сценарии сборки. Не изменять подмодуль и не брать системный curl.
if(CMAKE_VERSION VERSION_LESS 3.13)
    foreach(option BUILD_SHARED_LIBS BUILD_STATIC_LIBS BUILD_CURL_EXE BUILD_TESTING BUILD_EXAMPLES BUILD_LIBCURL_DOCS
            ENABLE_CURL_MANUAL CURL_DISABLE_INSTALL CURL_ENABLE_EXPORT_TARGET CURL_USE_PKGCONFIG
            CURL_USE_LIBPSL CURL_DISABLE_LDAP CURL_DISABLE_LDAPS CURL_DISABLE_SSH CURL_DISABLE_TELNET
            CURL_USE_LIBSSH2 CURL_USE_LIBSSH USE_LIBIDN2 USE_NGHTTP2 CURL_BROTLI CURL_ZSTD CURL_ZLIB
            CURL_USE_OPENSSL CURL_USE_SCHANNEL USE_APPLE_SECTRUST)
        if(DEFINED ${option})
            set(${option} "${${option}}" CACHE BOOL "Bundled curl build option" FORCE)
        endif()
    endforeach()
endif()
set(curl_sources "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
if(CMAKE_VERSION VERSION_LESS 3.18)
    include(PrepareSources.cmake)
    fvm_prepare_curl_sources(curl_sources "${curl_sources}")
endif()
add_subdirectory("${curl_sources}" "${CMAKE_CURRENT_BINARY_DIR}/sdk" EXCLUDE_FROM_ALL)
# EN: Old CMake builds curl from a staged copy. Its actual public headers
# must also be SYSTEM: MinGW's curl_off_t needs the LLP64 long long extension.
# RU: Старый CMake собирает curl из копии. Её реальные публичные заголовки
# также должны быть SYSTEM: curl_off_t в MinGW использует расширение LLP64 long long.
target_include_directories(libcurl_static SYSTEM INTERFACE
    "$<BUILD_INTERFACE:${curl_sources}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/upstream/include>")
