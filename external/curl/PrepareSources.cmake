# Copyright (c) 2026 bhgv
# EN: Adapt the pinned curl 8.23 build description for CMake 3.10.
# RU: Адаптировать сценарии сборки закреплённого curl 8.23 для CMake 3.10.


# EN: Stage the upstream source in the build tree. Translate the known newer
# CMake commands without changing source code, TLS selection or feature tests.
# Return the build-local directory in output; reject a changed upstream entry.
# RU: Скопировать исходники в каталог сборки. Заменить известные новые команды
# CMake без изменения кода, выбора TLS и проверок функций. Вернуть каталог
# через output; отклонить неожиданное изменение входного сценария upstream.
function(fvm_prepare_curl_sources output source)
    # EN: Scope this adaptation to the exact pinned build description.
    # RU: Применять адаптацию только к точно закреплённому сценарию сборки.
    file(READ "${source}/CMakeLists.txt" script)
    string(REPLACE "\r\n" "\n" script "${script}")
    string(SHA256 digest "${script}")
    if(NOT digest STREQUAL "90425e9ff3654938d1780703df0ecd9b6d48db8b01f206f5ce3aff66bbcffb38")
        message(FATAL_ERROR "Unreviewed curl CMakeLists.txt: update the CMake 3.10 adapter for the new source pin")
    endif()
    set(stage "${CMAKE_CURRENT_BINARY_DIR}/curl-cmake310")
    file(GLOB children "${source}/*")
    list(REMOVE_ITEM children "${source}/CMakeLists.txt")
    file(COPY ${children} DESTINATION "${stage}" PATTERN ".git" EXCLUDE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}/CMakeLists.txt")
    set(minimum "cmake_minimum_required(VERSION 3.18 FATAL_ERROR)")
    string(FIND "${script}" "${minimum}" offset)
    if(offset LESS 0)
        message(FATAL_ERROR "Unexpected curl build entry: recheck CMake 3.10 adapters for the new source pin")
    endif()
    string(REPLACE "${minimum}" "cmake_minimum_required(VERSION 3.10)" script "${script}")
    # EN: PREPEND is newer than 3.10; INSERT at index zero preserves order.
    # RU: PREPEND новее 3.10; INSERT с индексом ноль сохраняет порядок.
    string(REGEX REPLACE "list\\(PREPEND ([A-Za-z0-9_]+) " "list(INSERT \\1 0 " script "${script}")
    # EN: The two summaries are diagnostic only. CMake 3.10 has ordinary
    # list sorting, but no CASE option. No protocol or backend is removed.
    # RU: Две сводки — только диагностика. В CMake 3.10 есть обычная
    # сортировка без CASE. Ни один протокол или backend не удаляется.
    string(REPLACE "list(SORT _items CASE INSENSITIVE)" "list(SORT _items)" script "${script}")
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
