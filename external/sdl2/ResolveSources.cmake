# Copyright (c) 2026 bhgv
# EN: Resolve the initialized SDL2 submodule or cache its matching release sources.
# RU: Использовать инициализированный подмодуль SDL2 или кэш его исходного выпуска.


# EN: Return the source directory in output. The cache is private to the build
# and a failed download or extraction leaves no source directory to consume.
# RU: Вернуть каталог исходников через output. Кэш принадлежит сборке,
# а ошибка загрузки или извлечения не оставляет готового каталога исходников.
function(fvm_resolve_sdl2_sources output)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/upstream/CMakeLists.txt")
        set("${output}" "${CMAKE_CURRENT_SOURCE_DIR}/upstream" PARENT_SCOPE)
        return()
    endif()

    # release-2.32.10 is the same commit as the external/sdl2/upstream gitlink.
    set(release "SDL2-2.32.10")
    set(expected "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165")
    set(cache "${CMAKE_CURRENT_BINARY_DIR}/source-cache")
    set(source "${cache}/${release}")
    set(archive "${cache}/${release}.tar.gz")
    file(MAKE_DIRECTORY "${cache}")
    file(LOCK "${cache}/download.lock" GUARD FUNCTION TIMEOUT 120)
    if(NOT EXISTS "${source}/CMakeLists.txt")
        set(actual "")
        if(EXISTS "${archive}")
            file(SHA256 "${archive}" actual)
        endif()
        if(NOT actual STREQUAL expected)
            message(STATUS "Downloading ${release} sources for the SDL2 build")
            file(DOWNLOAD "https://www.libsdl.org/release/${release}.tar.gz" "${archive}.part"
                EXPECTED_HASH "SHA256=${expected}" TLS_VERIFY ON
                TIMEOUT 120 INACTIVITY_TIMEOUT 30 STATUS download_status)
            list(GET download_status 0 download_code)
            if(NOT download_code EQUAL 0)
                file(REMOVE "${archive}.part")
                message(FATAL_ERROR "Cannot fetch ${release}: ${download_status}. In a Git checkout, initialize external/sdl2/upstream.")
            endif()
            file(RENAME "${archive}.part" "${archive}")
        endif()

        set(stage "${cache}/extract")
        file(REMOVE_RECURSE "${stage}")
        file(MAKE_DIRECTORY "${stage}")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E tar xzf "${archive}"
            WORKING_DIRECTORY "${stage}" RESULT_VARIABLE unpack_status)
        if(NOT unpack_status STREQUAL "0" OR NOT EXISTS "${stage}/${release}/CMakeLists.txt")
            file(REMOVE_RECURSE "${stage}")
            message(FATAL_ERROR "Cannot extract the verified ${release} source archive")
        endif()
        file(RENAME "${stage}/${release}" "${source}")
        file(REMOVE_RECURSE "${stage}")
    endif()
    set("${output}" "${source}" PARENT_SCOPE)
endfunction()
