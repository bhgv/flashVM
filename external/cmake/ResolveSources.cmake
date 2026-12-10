# Copyright (c) 2026 bhgv
# EN: Resolve submodule sources or download a verified source archive into a build cache.
# RU: Найти исходники подмодуля или загрузить проверенный архив в кэш сборки.


# EN: Return the source directory in output. The release names the archive's
# root and sha256 pins its bytes at url and any additional mirror URLs.
# RU: Вернуть путь к исходникам через output. release задаёт корень архива,
# а sha256 закрепляет его содержимое по url и дополнительным адресам зеркал.
function(fvm_resolve_sources output release url sha256)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/upstream/CMakeLists.txt")
        set("${output}" "${CMAKE_CURRENT_SOURCE_DIR}/upstream" PARENT_SCOPE)
        return()
    endif()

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
        if(NOT actual STREQUAL sha256)
            set(verified FALSE)
            foreach(candidate IN ITEMS "${url}" ${ARGN})
                message(STATUS "Downloading ${release} sources from ${candidate}")
                file(DOWNLOAD "${candidate}" "${archive}.part" TLS_VERIFY ON
                    TIMEOUT 120 INACTIVITY_TIMEOUT 30 STATUS download_status)
                list(GET download_status 0 download_code)
                if(download_code EQUAL 0)
                    file(SHA256 "${archive}.part" actual)
                    if(actual STREQUAL sha256)
                        file(RENAME "${archive}.part" "${archive}")
                        set(verified TRUE)
                        break()
                    endif()
                    set(download_status "SHA-256 mismatch")
                endif()
                file(REMOVE "${archive}.part")
                message(STATUS "Download failed from ${candidate}: ${download_status}")
            endforeach()
            if(NOT verified)
                message(FATAL_ERROR "Cannot fetch ${release}. For an offline build, place the verified archive at ${archive} (SHA-256 ${sha256}).")
            endif()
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
