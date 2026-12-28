# Copyright (c) 2026 bhgv
# EN: Reuse one build-host AS3 compiler for the player and source fixtures.
# RU: Использовать один компилятор AS3 машины сборки для плеера и тестов.
include_guard(GLOBAL)

set(FVM_NATIVE_AS3_COMPILER "" CACHE FILEPATH "Existing host native-as3-movie executable")
set(fvm_native_as3_sdk "${CMAKE_CURRENT_LIST_DIR}")

# EN: Return the executable and optional build dependency to the caller.
# RU: Вернуть исполняемый файл и необязательную цель сборки вызывающему коду.
function(fvm_native_as3_host executable dependency)
    if(FVM_NATIVE_AS3_COMPILER)
        set(${executable} "${FVM_NATIVE_AS3_COMPILER}" PARENT_SCOPE)
        set(${dependency} "" PARENT_SCOPE)
        return()
    endif()
    set(build "${PROJECT_BINARY_DIR}/frontend/native-as3")
    set(compiler "${build}/native-as3-movie")
    if(CMAKE_HOST_WIN32)
        string(APPEND compiler ".exe")
    endif()
    if(NOT TARGET fvm_native_as3_tool)
        include(ExternalProject)
        if(CMAKE_CROSSCOMPILING)
            find_program(FVM_NATIVE_AS3_HOST_CC NAMES cc gcc clang NO_CMAKE_FIND_ROOT_PATH)
            if(NOT FVM_NATIVE_AS3_HOST_CC)
                message(FATAL_ERROR "The source AS3 build needs a build-host C compiler or FVM_NATIVE_AS3_COMPILER")
            endif()
        else()
            set(FVM_NATIVE_AS3_HOST_CC "${CMAKE_C_COMPILER}")
        endif()
        ExternalProject_Add(fvm_native_as3_tool
            SOURCE_DIR "${fvm_native_as3_sdk}" BINARY_DIR "${build}"
            CMAKE_ARGS "-DCMAKE_C_COMPILER=${FVM_NATIVE_AS3_HOST_CC}" "-DCMAKE_BUILD_TYPE=Release"
                "-DCMAKE_POLICY_VERSION_MINIMUM=3.10" "-DBUILD_TESTING=OFF"
            BUILD_COMMAND "${CMAKE_COMMAND}" --build . --config Release --target native-as3-movie
            BUILD_BYPRODUCTS "${compiler}" BUILD_ALWAYS ON INSTALL_COMMAND "")
    endif()
    set(${executable} "${compiler}" PARENT_SCOPE)
    set(${dependency} fvm_native_as3_tool PARENT_SCOPE)
endfunction()
