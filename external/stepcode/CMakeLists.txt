# Copyright (c) 2026 bhgv
# EN: Offline isolated STEPcode C11/C++11 build, compatible with CMake 3.10.
# RU: Автономная сборка STEPcode C11/C++11, совместимая с CMake 3.10.
cmake_minimum_required(VERSION 3.10)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(FlashVMStepcode LANGUAGES C CXX)
endif()
set(FVM_SC_UPSTREAM "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
include(SourceLists.cmake)
include(Config.cmake)

# EN: Apply only to the dependency targets, not the VM compiler profiles.
# RU: Только для целей зависимости, без изменения языковых профилей VM.
function(fvm_stepcode_target target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
        CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON)
    target_compile_definitions(${target} PUBLIC SC_STATIC)
    target_include_directories(${target} SYSTEM PUBLIC
        "${FVM_SC_UPSTREAM}/include" "${CMAKE_CURRENT_BINARY_DIR}/include")
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wno-pedantic)
    endif()
endfunction()

# The exchange reader/writer has no dependency on the EXPRESS compiler at runtime.
add_library(fvm_stepcode_runtime STATIC ${FVM_SC_UTIL} ${FVM_SC_DAI}
    ${FVM_SC_CORE} ${FVM_SC_EDITOR})
fvm_stepcode_target(fvm_stepcode_runtime)
if(WIN32)
    target_link_libraries(fvm_stepcode_runtime PUBLIC shlwapi)
endif()

# The local EXPRESS generator emits packed tables and C++ runtime bindings.
if(NOT CMAKE_CROSSCOMPILING)
    add_library(fvm_stepcode_express STATIC ${FVM_SC_EXPRESS})
    fvm_stepcode_target(fvm_stepcode_express)
    target_include_directories(fvm_stepcode_express PRIVATE
        "${FVM_SC_UPSTREAM}/src/express" "${FVM_SC_UPSTREAM}/src/express/generated")
    add_library(fvm_stepcode_exppp STATIC ${FVM_SC_EXPPP})
    fvm_stepcode_target(fvm_stepcode_exppp)
    target_include_directories(fvm_stepcode_exppp PRIVATE
        "${FVM_SC_UPSTREAM}/include/exppp" "${FVM_SC_UPSTREAM}/src/express")
    target_link_libraries(fvm_stepcode_exppp PUBLIC fvm_stepcode_express)

    add_executable(fvm_stepcode_exp2cxx ${FVM_SC_GENERATOR})
    fvm_stepcode_target(fvm_stepcode_exp2cxx)
    target_include_directories(fvm_stepcode_exp2cxx PRIVATE
        "${FVM_SC_UPSTREAM}/include/exppp" "${FVM_SC_UPSTREAM}/include/express")
    target_link_libraries(fvm_stepcode_exp2cxx PRIVATE fvm_stepcode_exppp)
    if(UNIX)
        target_link_libraries(fvm_stepcode_exp2cxx PRIVATE m)
    endif()
endif()

# EN: Profile descriptors are generated from the four included EXPRESS files.
# RU: Дескрипторы профилей генерируются из четырёх включённых EXPRESS-схем.
option(FVM_STEPCODE_C_IMAGES "Compile generated schema and complex descriptor images as C99" ON)
option(FVM_STEPCODE_HOST_TOOLS_ONLY "Configure only the local host generator and core" OFF)
set(stepcode_test_default ON)
if(DEFINED FVM_BUILD_TESTS)
    set(stepcode_test_default "${FVM_BUILD_TESTS}")
elseif(DEFINED MODELIO_BUILD_TESTS)
    set(stepcode_test_default "${MODELIO_BUILD_TESTS}")
endif()
option(FVM_STEPCODE_TESTS "Build STEP exchange roundtrip checks" ${stepcode_test_default})
set(FVM_STEPCODE_SCHEMAS "ap203;ap203e2;ap214;ap242" CACHE STRING
    "Semicolon-separated selected STEP protocol profiles")
set(FVM_STEPCODE_METADATA "structural" CACHE STRING
    "Descriptor metadata: structural (exchange) or full (including schema texts)")
if(NOT FVM_STEPCODE_HOST_TOOLS_ONLY AND NOT FVM_STEPCODE_SCHEMAS)
    message(FATAL_ERROR "Select at least one STEPcode schema or disable FVM_BUILD_STEPCODE")
endif()
list(REMOVE_DUPLICATES FVM_STEPCODE_SCHEMAS)
set_property(CACHE FVM_STEPCODE_METADATA PROPERTY STRINGS structural full)
if(NOT FVM_STEPCODE_METADATA MATCHES "^(structural|full)$")
    message(FATAL_ERROR "FVM_STEPCODE_METADATA must be structural or full")
endif()
if(NOT FVM_STEPCODE_HOST_TOOLS_ONLY)
    if(CMAKE_CROSSCOMPILING)
        include(HostGenerator.cmake)
    else()
        set(FVM_SC_GENERATOR_EXE "$<TARGET_FILE:fvm_stepcode_exp2cxx>")
        set(FVM_SC_GENERATOR_DEP fvm_stepcode_exp2cxx)
    endif()

    include(Schemas.cmake)
    add_library(fvm_stepcode INTERFACE)
    target_link_libraries(fvm_stepcode INTERFACE fvm_stepcode_runtime)
    if(FVM_STEPCODE_TESTS)
        enable_testing()
    endif()
    add_custom_target(fvm_stepcode_profiles)
    foreach(profile IN LISTS FVM_STEPCODE_SCHEMAS)
        fvm_stepcode_add_schema("${profile}")
        target_link_libraries(fvm_stepcode INTERFACE "fvm_stepcode_${profile}")
        add_dependencies(fvm_stepcode_profiles "fvm_stepcode_${profile}")
    endforeach()
    if(FVM_STEPCODE_TESTS)
        add_custom_target(fvm_stepcode_checks DEPENDS fvm_stepcode_profiles)
        add_test(NAME fvm_stepcode_complex_names COMMAND "${CMAKE_COMMAND}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/complex_names.cmake")
        if(FVM_STEPCODE_SCHEMAS)
            add_executable(fvm_stepcode_profiles_link tests/profiles_link.cpp)
            fvm_stepcode_target(fvm_stepcode_profiles_link)
            target_link_libraries(fvm_stepcode_profiles_link PRIVATE fvm_stepcode)
            foreach(profile IN LISTS FVM_STEPCODE_SCHEMAS)
                string(TOUPPER "${profile}" profile_upper)
                target_compile_definitions(fvm_stepcode_profiles_link PRIVATE
                    "FVM_SC_HAS_${profile_upper}=1")
                add_dependencies(fvm_stepcode_checks "fvm_stepcode_${profile}_roundtrip")
            endforeach()
            add_dependencies(fvm_stepcode_checks fvm_stepcode_profiles_link)
            add_test(NAME fvm_stepcode_profiles_link COMMAND fvm_stepcode_profiles_link)
        endif()
    endif()
endif()
