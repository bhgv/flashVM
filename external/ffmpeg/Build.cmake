# Copyright (c) 2026 bhgv
# EN: Build the selected FFmpeg SDK from the pinned checkout and target compiler.
# RU: Собирать выбранный SDK FFmpeg из закреплённых исходников целевым компилятором.
include(ExternalProject)
set(ffmpeg_source "${FVM_EXTERNAL_ROOT}/ffmpeg/upstream")
if(NOT EXISTS "${ffmpeg_source}/configure")
    message(FATAL_ERROR "Missing FFmpeg sources. Run git submodule update --init --recursive.")
endif()
if(CMAKE_VERSION VERSION_LESS 3.26)
    message(FATAL_ERROR "The source-built MEDIA profile requires CMake 3.26 or an explicit FVM_FFMPEG_ROOT")
endif()

find_program(FVM_FFMPEG_SHELL NAMES sh bash REQUIRED)
find_program(FVM_FFMPEG_MAKE NAMES gmake make REQUIRED)
set(FVM_FFMPEG_JOBS 4 CACHE STRING "Parallel jobs for FFmpeg's GNU Make build")
set(FVM_FFMPEG_CONFIGURE_FLAGS "" CACHE STRING "Extra target-specific FFmpeg configure arguments")

set(ffmpeg_sdk "${CMAKE_CURRENT_BINARY_DIR}/sdk")
set(ffmpeg_os "${CMAKE_SYSTEM_NAME}")
string(TOLOWER "${ffmpeg_os}" ffmpeg_os)
set(ffmpeg_cpu "${CMAKE_SYSTEM_PROCESSOR}")
string(STRIP "${CMAKE_C_COMPILER} ${CMAKE_C_COMPILER_ARG1}" ffmpeg_cc)
set(ffmpeg_tools "--cc=${ffmpeg_cc}" "--ar=${CMAKE_AR}" "--nm=${CMAKE_NM}"
    "--ranlib=${CMAKE_RANLIB}" "--strip=${CMAKE_STRIP}")
set(ffmpeg_flags "")
if(MSVC)
    # FFmpeg's Windows configure and Make run inside a developer shell.
    set(ffmpeg_tools "--toolchain=msvc")
elseif(FVM_ZIG_TARGET)
    set(ffmpeg_tools "--cc=${ffmpeg_cc} -target ${FVM_ZIG_TARGET}"
        "--ar=${FVM_ZIG_EXECUTABLE} ar" "--ranlib=${FVM_ZIG_EXECUTABLE} ranlib" "--nm=${CMAKE_NM}")
endif()
if(WIN32)
    set(ffmpeg_os mingw32)
    if(CMAKE_VS_PLATFORM_NAME STREQUAL "ARM64" OR CMAKE_C_COMPILER_ARCHITECTURE_ID STREQUAL "ARM64")
        set(ffmpeg_cpu aarch64)
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(ffmpeg_cpu x86_64)
    else()
        set(ffmpeg_cpu i686)
    endif()
elseif(APPLE)
    if(CMAKE_OSX_ARCHITECTURES MATCHES ";")
        message(FATAL_ERROR "Build a separate FFmpeg SDK per macOS architecture or supply FVM_FFMPEG_ROOT")
    elseif(CMAKE_OSX_ARCHITECTURES)
        set(ffmpeg_cpu "${CMAKE_OSX_ARCHITECTURES}")
        string(APPEND ffmpeg_flags " -arch ${ffmpeg_cpu}")
    endif()
    if(CMAKE_OSX_DEPLOYMENT_TARGET)
        string(APPEND ffmpeg_flags " -mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
    endif()
endif()
if(CMAKE_C_COMPILER_TARGET)
    string(APPEND ffmpeg_flags " --target=${CMAKE_C_COMPILER_TARGET}")
endif()
if(CMAKE_SYSROOT)
    string(APPEND ffmpeg_flags " --sysroot=${CMAKE_SYSROOT}")
elseif(APPLE AND IS_DIRECTORY "${CMAKE_OSX_SYSROOT}")
    string(APPEND ffmpeg_flags " -isysroot ${CMAKE_OSX_SYSROOT}")
endif()

set(ffmpeg_target_options "")
if(CMAKE_CROSSCOMPILING)
    list(APPEND ffmpeg_target_options --enable-cross-compile)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND ffmpeg_target_options --enable-indev=v4l2)
endif()
file(MAKE_DIRECTORY "${ffmpeg_sdk}/include")
set(ffmpeg_products "")
foreach(component IN LISTS ffmpeg_components)
    list(APPEND ffmpeg_products "${ffmpeg_sdk}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}${component}${CMAKE_STATIC_LIBRARY_SUFFIX}")
endforeach()
ExternalProject_Add(fvm_ffmpeg_sdk
    SOURCE_DIR "${ffmpeg_source}"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/build"
    INSTALL_DIR "${ffmpeg_sdk}"
    UPDATE_COMMAND ""
    CONFIGURE_COMMAND "${FVM_FFMPEG_SHELL}" "${ffmpeg_source}/configure"
        "--prefix=<INSTALL_DIR>" "--target-os=${ffmpeg_os}" "--arch=${ffmpeg_cpu}"
        ${ffmpeg_tools} ${ffmpeg_target_options}
        "--extra-cflags=${ffmpeg_flags}" "--extra-ldflags=${ffmpeg_flags}"
        --disable-programs --disable-doc --disable-network --disable-autodetect
        --disable-everything --disable-x86asm --disable-stripping --disable-avfilter --disable-postproc
        --enable-static --disable-shared --enable-pic
        --enable-avdevice --enable-avformat --enable-avcodec --enable-swresample --enable-swscale
        --enable-protocol=file --enable-demuxer=wav,mp3,flv,mov,matroska,ogg,rawvideo,s16le,image2,nut
        --enable-decoder=pcm_s16le,pcm_u8,mp3float,aac,flv,h263,vp6,vp6f,vp6a,flashsv,flashsv2,h264,rawvideo,bmp,ppm,png,vorbis
        ${FVM_FFMPEG_CONFIGURE_FLAGS}
    BUILD_COMMAND "${FVM_FFMPEG_MAKE}" "-j${FVM_FFMPEG_JOBS}"
    INSTALL_COMMAND "${FVM_FFMPEG_MAKE}" install
    INSTALL_BYPRODUCTS ${ffmpeg_products})
