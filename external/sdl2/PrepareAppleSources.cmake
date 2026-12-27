# Copyright (c) 2026 bhgv
# EN: Retain strong/weak Apple framework linkage on CMake 3.10.
# RU: Сохранить сильную/слабую линковку Apple frameworks на CMake 3.10.


# EN: Copy source's pinned SDL2 build description into the build tree and
# translate framework generator expressions to Clang linker flags. These
# flags mirror SDL2's own pkg-config equivalents. Return the staged directory
# through output. Reject unknown input rather than modifying an upstream checkout.
# RU: Скопировать закреплённый сценарий SDL2 из source в каталог сборки и
# преобразовать генераторные выражения frameworks во флаги линкера Clang.
# Флаги соответствуют вариантам SDL2 в pkg-config. Вернуть каталог в output.
# Отклонить неизвестные исходники, не изменяя upstream.
function(fvm_prepare_sdl2_apple_sources output source)
    file(READ "${source}/CMakeLists.txt" script)
    string(REPLACE "\r\n" "\n" script "${script}")
    string(SHA256 digest "${script}")
    if(NOT digest STREQUAL "3a57962621fa8f491be25b0ec5dfd7f1b89acfab59f0bca0dd7c8e051c6f51d4")
        message(FATAL_ERROR "Unreviewed SDL2 CMakeLists.txt: update the old-CMake Apple adapter for the new source pin")
    endif()
    set(stage "${CMAKE_CURRENT_BINARY_DIR}/sdl2-apple-cmake310")
    file(GLOB children "${source}/*")
    list(REMOVE_ITEM children "${source}/CMakeLists.txt")
    file(COPY ${children} DESTINATION "${stage}" PATTERN ".git" EXCLUDE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}/CMakeLists.txt")
    # EN: Keep the old top-level minimum; do not change framework selection.
    # RU: Сохранить старый минимум в начале файла; выбор frameworks неизменен.
    string(REPLACE "cmake_minimum_required(VERSION 3.24)"
        "# FlashVM: framework expressions translated to Clang flags." script "${script}")
    string(REGEX REPLACE "\\$<LINK_LIBRARY:FRAMEWORK,([A-Za-z0-9_]+)>"
        "-Wl,-framework,\\1" script "${script}")
    string(REGEX REPLACE "\\$<LINK_LIBRARY:WEAK_FRAMEWORK,([A-Za-z0-9_]+)>"
        "-Wl,-weak_framework,\\1" script "${script}")
    string(REPLACE "-Wl,-framework,Coremotion" "-Wl,-framework,CoreMotion" script "${script}")
    if(script MATCHES "\\$<LINK_LIBRARY:(WEAK_)?FRAMEWORK,")
        message(FATAL_ERROR "Untranslated SDL2 Apple framework expression")
    endif()
    set(destination "${stage}/CMakeLists.txt")
    if(EXISTS "${destination}")
        file(READ "${destination}" previous)
        if(previous STREQUAL script)
            set("${output}" "${stage}" PARENT_SCOPE)
            return()
        endif()
    endif()
    file(WRITE "${destination}" "${script}")
    set("${output}" "${stage}" PARENT_SCOPE)
endfunction()
