# Copyright (c) 2026 bhgv
# EN: Build the native schema generator from the checked-in source on a cross build.
# RU: Собирать нативный генератор схем из включённых исходников при кросс-сборке.
include(ExternalProject)
set(FVM_STEPCODE_HOST_EXP2CXX "" CACHE FILEPATH "Optional prebuilt native generator from this source revision")
set(FVM_STEPCODE_HOST_CC "" CACHE FILEPATH "Native C compiler for automatic host generator")
set(FVM_STEPCODE_HOST_CXX "" CACHE FILEPATH "Native C++ compiler for automatic host generator")
set(FVM_STEPCODE_HOST_C_FLAGS "" CACHE STRING "Optional host-only C flags")
set(FVM_STEPCODE_HOST_CXX_FLAGS "" CACHE STRING "Optional host-only C++ flags")
set(FVM_STEPCODE_HOST_LINK_FLAGS "" CACHE STRING "Optional host-only linker flags")
set(FVM_STEPCODE_HOST_GENERATOR "${CMAKE_GENERATOR}" CACHE STRING "Native CMake build-system generator")
if(FVM_STEPCODE_HOST_EXP2CXX)
    if(NOT EXISTS "${FVM_STEPCODE_HOST_EXP2CXX}")
        message(FATAL_ERROR "FVM_STEPCODE_HOST_EXP2CXX does not exist: ${FVM_STEPCODE_HOST_EXP2CXX}")
    endif()
    set(FVM_SC_GENERATOR_EXE "${FVM_STEPCODE_HOST_EXP2CXX}")
    set(FVM_SC_GENERATOR_DEP "${FVM_STEPCODE_HOST_EXP2CXX}")
else()
    set(host_dir "${CMAKE_CURRENT_BINARY_DIR}/native-generator")
    set(host_name fvm_stepcode_exp2cxx)
    if(CMAKE_HOST_WIN32)
        set(host_name "${host_name}.exe")
    endif()
    set(FVM_SC_GENERATOR_EXE "${host_dir}/bin/${host_name}")
    set(host_args "-DFVM_STEPCODE_HOST_TOOLS_ONLY=ON" "-DFVM_STEPCODE_TESTS=OFF"
        "-DCMAKE_C_FLAGS=${FVM_STEPCODE_HOST_C_FLAGS}"
        "-DCMAKE_CXX_FLAGS=${FVM_STEPCODE_HOST_CXX_FLAGS}"
        "-DCMAKE_EXE_LINKER_FLAGS=${FVM_STEPCODE_HOST_LINK_FLAGS}"
        "-DCMAKE_BUILD_TYPE=Release" "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=${host_dir}/bin"
        "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE=${host_dir}/bin")
    if(NOT CMAKE_HOST_WIN32)
        # Never look in the target sysroot for the tool that must run on the host.
        find_program(FVM_SC_NATIVE_CC NAMES cc gcc clang NO_CMAKE_FIND_ROOT_PATH)
        find_program(FVM_SC_NATIVE_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH)
    endif()
    if(FVM_STEPCODE_HOST_CC)
        set(FVM_SC_NATIVE_CC "${FVM_STEPCODE_HOST_CC}")
    endif()
    if(FVM_STEPCODE_HOST_CXX)
        set(FVM_SC_NATIVE_CXX "${FVM_STEPCODE_HOST_CXX}")
    endif()
    if(NOT CMAKE_HOST_WIN32 AND (NOT FVM_SC_NATIVE_CC OR NOT FVM_SC_NATIVE_CXX))
        message(FATAL_ERROR "STEPcode needs native C/C++ compilers; set FVM_STEPCODE_HOST_CC/CXX or supply FVM_STEPCODE_HOST_EXP2CXX")
    endif()
    if(FVM_SC_NATIVE_CC)
        list(APPEND host_args "-DCMAKE_C_COMPILER=${FVM_SC_NATIVE_CC}")
    endif()
    if(FVM_SC_NATIVE_CXX)
        list(APPEND host_args "-DCMAKE_CXX_COMPILER=${FVM_SC_NATIVE_CXX}")
    endif()
    # Configure with no target toolchain, sysroot or target C/C++ flags.
    ExternalProject_Add(fvm_stepcode_host_generator
        SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}"
        BINARY_DIR "${host_dir}/build"
        PREFIX "${host_dir}/project"
        CONFIGURE_COMMAND "${CMAKE_COMMAND}" -G "${FVM_STEPCODE_HOST_GENERATOR}"
            ${host_args} "${CMAKE_CURRENT_SOURCE_DIR}"
        BUILD_COMMAND "${CMAKE_COMMAND}" --build "${host_dir}/build"
            --config Release --target fvm_stepcode_exp2cxx
        BUILD_ALWAYS 1
        BUILD_BYPRODUCTS "${FVM_SC_GENERATOR_EXE}"
        INSTALL_COMMAND "")
    set(FVM_SC_GENERATOR_DEP fvm_stepcode_host_generator "${FVM_SC_GENERATOR_EXE}")
endif()
