# Copyright (c) 2026 bhgv
# EN: Build the bundled JSON-GLib C library for the private Linux Clutter SDK.
# RU: Собрать JSON-GLib из вложенных исходников для частного Linux SDK Clutter.
cmake_minimum_required(VERSION 3.10)
project(FlashVMJsonGlib VERSION 1.6.6 LANGUAGES C)

set(source_root "${CMAKE_CURRENT_SOURCE_DIR}/upstream")

find_package(PkgConfig REQUIRED)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0>=2.54.0)
pkg_get_variable(glib_mkenums glib-2.0 glib_mkenums)
if(NOT EXISTS "${glib_mkenums}")
    find_program(GLIB_MKENUMS glib-mkenums)
    if(NOT GLIB_MKENUMS)
        message(FATAL_ERROR "The GLib development tools must provide glib-mkenums")
    endif()
    set(glib_mkenums "${GLIB_MKENUMS}")
endif()

include(CheckIncludeFile)
check_include_file(unistd.h HAVE_UNISTD_H)
configure_file(config.h.in config.h)
configure_file(json-glib-1.0.pc.in json-glib-1.0.pc @ONLY)
set(JSON_MAJOR_VERSION "${PROJECT_VERSION_MAJOR}")
set(JSON_MINOR_VERSION "${PROJECT_VERSION_MINOR}")
set(JSON_MICRO_VERSION "${PROJECT_VERSION_PATCH}")
set(JSON_VERSION "${PROJECT_VERSION}")
set(source "${source_root}/json-glib")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/json-glib")
configure_file("${source}/json-version.h.in" "${generated}/json-version.h" @ONLY)

set(headers json-builder.h json-generator.h json-gobject.h json-gvariant.h
    json-parser.h json-path.h json-reader.h json-types.h json-utils.h json-version-macros.h)
foreach(extension IN ITEMS h c)
    execute_process(COMMAND "${glib_mkenums}" --template "json-enum-types.${extension}.in" ${headers}
        WORKING_DIRECTORY "${source}" OUTPUT_FILE "${generated}/json-enum-types.${extension}"
        RESULT_VARIABLE generator_status)
    if(NOT generator_status STREQUAL "0")
        message(FATAL_ERROR "glib-mkenums could not generate json-enum-types.${extension}")
    endif()
endforeach()

set(sources json-array.c json-builder.c json-debug.c json-gboxed.c json-generator.c
    json-gobject.c json-gvariant.c json-node.c json-object.c json-parser.c json-path.c
    json-reader.c json-scanner.c json-serializable.c json-utils.c json-value.c)
set(inputs "${generated}/json-enum-types.c")
foreach(unit IN LISTS sources)
    list(APPEND inputs "${source}/${unit}")
endforeach()
add_library(json-glib-1.0 STATIC ${inputs})
set_target_properties(json-glib-1.0 PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON)
target_include_directories(json-glib-1.0 PRIVATE "${source}" "${source_root}"
    "${CMAKE_CURRENT_BINARY_DIR}" "${generated}")
target_compile_definitions(json-glib-1.0 PRIVATE JSON_COMPILATION G_LOG_DOMAIN="Json"
    G_LOG_USE_STRUCTURED=1)
target_link_libraries(json-glib-1.0 PRIVATE PkgConfig::GIO)

set(header_dir include/json-glib-1.0/json-glib)
install(TARGETS json-glib-1.0 ARCHIVE DESTINATION lib)
install(FILES "${source}/json-glib.h" "${generated}/json-version.h"
    "${generated}/json-enum-types.h" DESTINATION "${header_dir}")
foreach(header IN LISTS headers)
    install(FILES "${source}/${header}" DESTINATION "${header_dir}")
endforeach()
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/json-glib-1.0.pc" DESTINATION lib/pkgconfig)
install(FILES "${source_root}/COPYING" DESTINATION share/licenses/json-glib)
