# Copyright (c) 2026 bhgv
# EN: Probe the platform for the retained STEPcode config template.
# RU: Проверить платформу для сохранённого шаблона config STEPcode.
include(CheckIncludeFile)
include(CheckSymbolExists)
include(CheckTypeSize)
include(CMakePushCheckState)
cmake_push_check_state(RESET)
set(CMAKE_C_STANDARD 11)
foreach(header ndir.h stdint.h sys/stat.h sys/param.h sysent.h unistd.h
        dirent.h stdbool.h process.h io.h)
    string(TOUPPER "${header}" header_key)
    string(REGEX REPLACE "[./]" "_" header_key "${header_key}")
    check_include_file("${header}" "FVM_SC_HAVE_${header_key}")
    set("HAVE_${header_key}" "${FVM_SC_HAVE_${header_key}}")
endforeach()
check_symbol_exists(abs "stdlib.h" FVM_SC_HAVE_ABS)
check_symbol_exists(memcpy "string.h" FVM_SC_HAVE_MEMCPY)
check_symbol_exists(memmove "string.h" FVM_SC_HAVE_MEMMOVE)
check_symbol_exists(getopt "getopt.h" FVM_SC_HAVE_GETOPT)
check_symbol_exists(vsnprintf "stdio.h" FVM_SC_HAVE_VSNPRINTF)
check_type_size("ssize_t" FVM_SC_SSIZE_T)
foreach(symbol ABS MEMCPY MEMMOVE GETOPT VSNPRINTF)
    set("HAVE_${symbol}" "${FVM_SC_HAVE_${symbol}}")
endforeach()
set(HAVE_SSIZE_T "${HAVE_FVM_SC_SSIZE_T}")
set(SC_VERSION "0.8.1")
# Both the generator and runtime are isolated C++11 targets.
set(HAVE_NULLPTR 1)
configure_file("${FVM_SC_UPSTREAM}/include/config.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/config.h" @ONLY)
cmake_pop_check_state()
