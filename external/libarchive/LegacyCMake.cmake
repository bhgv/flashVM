# Copyright (c) 2026 bhgv
# EN: Adapt the pinned libarchive CMake entry point in a private build copy.
# RU: Адаптировать точку входа CMake закреплённой libarchive в копии сборки.


# EN: Copy the source tree to the build directory and return its path as output.
# RU: Скопировать исходники в каталог сборки и вернуть его путь через output.
function(fvm_libarchive_legacy_sources source output)
    set(stage "${CMAKE_CURRENT_BINARY_DIR}/legacy-source")
    file(GLOB entries "${source}/*")
    list(REMOVE_ITEM entries "${source}/.git" "${source}/CMakeLists.txt")
    file(COPY ${entries} DESTINATION "${stage}")
    file(READ "${source}/CMakeLists.txt" configuration)
    set(requirement "cmake_minimum_required(VERSION 3.17 FATAL_ERROR)")
    string(FIND "${configuration}" "${requirement}" position)
    if(position LESS 0)
        message(FATAL_ERROR "The pinned libarchive CMake entry point has changed; review its legacy build adapter.")
    endif()
    string(REPLACE "${requirement}" "cmake_minimum_required(VERSION 3.10)" configuration "${configuration}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/LegacyEntry.cmake.in" "${stage}/CMakeLists.txt" @ONLY)
    set("${output}" "${stage}" PARENT_SCOPE)
endfunction()
