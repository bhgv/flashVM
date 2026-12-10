# Copyright (c) 2026 bhgv
# EN: Adapt the pinned SDL 3.4.22 build scripts in the build directory.
# RU: Адаптировать сценарии сборки SDL 3.4.22 в каталоге сборки.


# EN: Apply the remaining linker switches to target with the given visibility.
# RU: Передать оставшиеся ключи компоновщика цели target с областью visibility.
function(fvm_sdl3_link_options target visibility)
    if(ARGN)
        target_link_libraries("${target}" "${visibility}" ${ARGN})
    endif()
endfunction()


# EN: Add the remaining library directories to target with the given visibility.
# RU: Добавить оставшиеся каталоги библиотек для target с областью visibility.
function(fvm_sdl3_link_directories target visibility)
    set(prefix "-L")
    if(MSVC)
        set(prefix "-LIBPATH:")
    endif()
    foreach(directory IN LISTS ARGN)
        target_link_libraries("${target}" "${visibility}" "${prefix}\"${directory}\"")
    endforeach()
endfunction()


# EN: Join the remaining package fragments with separator and return them in output.
# RU: Соединить фрагменты конфигурации через separator и вернуть их в output.
function(fvm_sdl3_join separator output)
    string(REPLACE ";" "${separator}" joined "${ARGN}")
    set("${output}" "${joined}" PARENT_SCOPE)
endfunction()


# EN: Translate newer commands in a pinned SDL script and return it through output.
# RU: Заменить новые команды в закреплённом сценарии SDL и вернуть его через output.
function(fvm_adapt_sdl3_cmake310 output contents)
    string(REPLACE "cmake_minimum_required(VERSION 3.16...4.4)"
        "cmake_minimum_required(VERSION 3.10)" contents "${contents}")
    string(REPLACE " CONFIGURE_DEPENDS " " " contents "${contents}")
    string(REPLACE "target_link_options(" "fvm_sdl3_link_options(" contents "${contents}")
    string(REPLACE "target_link_directories(" "fvm_sdl3_link_directories(" contents "${contents}")
    string(REPLACE "SHELL:-s MAIN_COMPAT=0" "-sMAIN_COMPAT=0" contents "${contents}")
    string(REPLACE "string(JOIN " "fvm_sdl3_join(" contents "${contents}")
    string(REPLACE "$<COMPILE_LANGUAGE:C,CXX>"
        "$<OR:$<STREQUAL:$<COMPILE_LANGUAGE>,C>,$<STREQUAL:$<COMPILE_LANGUAGE>,CXX>>"
        contents "${contents}")
    string(REPLACE [=[file(READ_SYMLINK "${PATH}" p)]=]
        [=[get_filename_component(p "${PATH}" REALPATH)]=] contents "${contents}")
    string(REPLACE "list(APPEND CMAKE_REQUIRED_LINK_OPTIONS "
        "list(APPEND CMAKE_REQUIRED_LIBRARIES " contents "${contents}")
    string(REPLACE [=[list(POP_FRONT "${_link_libraries}")]=]
        [=[if(${_link_libraries})
    list(REMOVE_AT "${_link_libraries}" 0)
  endif()]=] contents "${contents}")
    # EN: Compare normalized hex digits because CMake 3.10 math accepts decimal literals.
    # RU: Сравнить нормализованные шестнадцатеричные цифры, поскольку math в CMake 3.10 принимает десятичные литералы.
    string(REPLACE [=[math(EXPR LibUSB_MIN_API_VERSION_decimal "${LibUSB_MIN_API_VERSION}")
  math(EXPR LibUSB_API_VERSION_decimal "${LibUSB_API_VERSION}")
  if(NOT LibUSB_MIN_API_VERSION_decimal LESS_EQUAL LibUSB_API_VERSION_decimal)]=]
        [=[string(REGEX REPLACE "^0x0*" "" LibUSB_MIN_API_DIGITS "${LibUSB_MIN_API_VERSION}")
  string(REGEX REPLACE "^0x0*" "" LibUSB_API_DIGITS "${LibUSB_API_VERSION}")
  string(TOLOWER "${LibUSB_API_DIGITS}" LibUSB_API_DIGITS)
  string(LENGTH "${LibUSB_MIN_API_DIGITS}" LibUSB_MIN_API_LENGTH)
  string(LENGTH "${LibUSB_API_DIGITS}" LibUSB_API_LENGTH)
  if(LibUSB_API_LENGTH LESS LibUSB_MIN_API_LENGTH OR
     (LibUSB_API_LENGTH EQUAL LibUSB_MIN_API_LENGTH AND LibUSB_API_DIGITS STRLESS LibUSB_MIN_API_DIGITS))]=]
        contents "${contents}")
    # EN: Publish the imported target missing from older FindALSA modules.
    # RU: Создать импортированную цель для старых модулей FindALSA.
    string(REPLACE [=[find_package(ALSA MODULE)]=]
        [=[find_package(ALSA MODULE)
    if(ALSA_FOUND AND NOT TARGET ALSA::ALSA)
      add_library(ALSA::ALSA UNKNOWN IMPORTED)
      set_target_properties(ALSA::ALSA PROPERTIES
        IMPORTED_LOCATION "${ALSA_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${ALSA_INCLUDE_DIRS}")
    endif()]=] contents "${contents}")
    set("${output}" "${contents}" PARENT_SCOPE)
endfunction()


# EN: Copy source and adapt its CMake scripts for the embedded static SDK.
# Return the build-local directory in output and preserve unchanged timestamps.
# RU: Скопировать source и адаптировать сценарии CMake статического SDK.
# Вернуть каталог сборки в output и сохранить даты неизменившихся файлов.
function(fvm_prepare_sdl3_sources output source)
    get_filename_component(release "${source}" NAME)
    set(stage "${CMAKE_CURRENT_BINARY_DIR}/${release}-flashvm")
    file(GLOB release_files "${source}/*")
    list(REMOVE_ITEM release_files "${source}/CMakeLists.txt")
    file(COPY ${release_files} DESTINATION "${stage}"
        PATTERN ".git" EXCLUDE
        PATTERN "sdlcommands.cmake" EXCLUDE
        PATTERN "sdlcompilers.cmake" EXCLUDE
        PATTERN "sdlchecks.cmake" EXCLUDE
        PATTERN "macros.cmake" EXCLUDE
        PATTERN "PkgConfigHelper.cmake" EXCLUDE
        PATTERN "FindLibUSB.cmake" EXCLUDE)

    foreach(manifest CMakeLists.txt cmake/sdlcommands.cmake cmake/sdlcompilers.cmake cmake/sdlchecks.cmake
            cmake/macros.cmake cmake/PkgConfigHelper.cmake cmake/FindLibUSB.cmake)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}/${manifest}")
        file(READ "${source}/${manifest}" contents)
        if(CMAKE_VERSION VERSION_LESS 3.16)
            fvm_adapt_sdl3_cmake310(contents "${contents}")
        endif()
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND manifest STREQUAL "cmake/sdlchecks.cmake")
            # EN: Keep SDL's feature probes and skip only the extensions they cannot enable.
            # RU: Сохранить проверки SDL и пропускать только недоступные расширения.
            string(REGEX REPLACE "SDL_missing_dependency\\(([A-Z0-9_]+) SDL_X11_[A-Z0-9_]+\\)"
                "message(STATUS \"Bundled SDL3: optional X11 extension \\1 will be skipped (development files not found)\")"
                contents "${contents}")
        endif()

        set(destination "${stage}/${manifest}")
        if(EXISTS "${destination}")
            file(READ "${destination}" previous)
            if(previous STREQUAL contents)
                continue()
            endif()
        endif()
        file(WRITE "${destination}" "${contents}")
    endforeach()
    set("${output}" "${stage}" PARENT_SCOPE)
endfunction()
