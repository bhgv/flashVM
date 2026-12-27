# Copyright (c) 2026 bhgv
# EN: Add pinned source dependencies once to any of the project entry points.
# RU: Однократно подключать закреплённые исходники из любой точки входа сборки.
set(FVM_EXTERNAL_ROOT "${CMAKE_CURRENT_LIST_DIR}")

# Add a checked-in dependency on demand. New upstreams use their own CMake policies.
function(fvm_add_external directory target)
    if(TARGET "${target}")
        return()
    endif()
    if(NOT EXISTS "${FVM_EXTERNAL_ROOT}/${directory}/CMakeLists.txt")
        message(FATAL_ERROR "Missing dependency ${directory} under ${FVM_EXTERNAL_ROOT}")
    endif()
    add_subdirectory("${FVM_EXTERNAL_ROOT}/${directory}"
        "${CMAKE_BINARY_DIR}/bundled/${directory}" EXCLUDE_FROM_ALL)
endfunction()

# Legacy source builds also use this zlib target without loading the FlashVM host.
function(fvm_add_zlib)
    if(NOT TARGET fvm_zlib)
        add_subdirectory("${FVM_EXTERNAL_ROOT}/../flashVM/external/zlib"
            "${CMAKE_BINARY_DIR}/bundled/zlib" EXCLUDE_FROM_ALL)
    endif()
endfunction()

# Use an explicitly selected SDL2 SDK for existing packaging builds.
function(fvm_add_sdl2)
    if(TARGET SDL2::SDL2)
        return()
    endif()
    if(SDL2_DIR)
        find_package(SDL2 2.0.9 CONFIG REQUIRED)
    else()
        fvm_add_external(sdl2 SDL2::SDL2)
    endif()
endfunction()

# The static amalgamation is shared by the VM and DisVM volumes.
function(fvm_add_sqlite)
    fvm_add_external(sqlite fvm_sqlite)
endfunction()

# EN: Only source (one host adapter with AWS-LC headers) needs a newer C mode.
# Use COMPILE_FLAGS, supported per source in 3.10; SOURCE COMPILE_OPTIONS is newer.
# RU: Только source (один адаптер хоста с заголовками AWS-LC) требует нового C.
# COMPILE_FLAGS поддерживается для исходника в 3.10; SOURCE COMPILE_OPTIONS новее.
function(fvm_use_tls_headers source)
    if(MSVC)
        set_property(SOURCE "${source}" APPEND_STRING PROPERTY COMPILE_FLAGS " /std:c11")
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        set_property(SOURCE "${source}" APPEND_STRING PROPERTY COMPILE_FLAGS " -std=c99")
    endif()
endfunction()
