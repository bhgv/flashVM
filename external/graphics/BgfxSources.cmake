# Copyright (c) 2026 bhgv
# EN: The compatibility group is pinned to one upstream recipe revision.
# RU: Группа совместимости закреплена по одной версии upstream-рецепта.


# EN: Verify local source markers and exact clean Git checkout for one dependency.
# name selects a repository under external/graphics. sha is the reviewed
# commit and marker identifies a required source header. Refuse missing or
# modified snapshots instead of silently downloading or searching a system SDK.
# RU: Проверить файл и точную чистую Git-версию одной зависимости.
# name — каталог external/graphics, sha — проверенный коммит, marker — заголовок.
# При отсутствии или изменении отказаться, не скачивать и не искать SDK системы.
function(fvm_check_bgfx_source name sha marker root)
    set(source "${root}/${name}/upstream")
    if(NOT EXISTS "${source}/${marker}")
        message(FATAL_ERROR
            "Missing bundled ${name} sources. Initialize external/graphics/${name}/upstream at the pinned revision.")
    endif()
    if(NOT EXISTS "${source}/.git")
        message(FATAL_ERROR "The ${name} admission check requires its pinned Git checkout")
    endif()
    if(NOT GIT_EXECUTABLE)
        message(FATAL_ERROR "Git is required for explicit source provenance verification")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source}" rev-parse HEAD
        RESULT_VARIABLE status OUTPUT_VARIABLE head OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT "${status}" STREQUAL "0" OR NOT "${head}" STREQUAL "${sha}")
        message(FATAL_ERROR "Wrong ${name} revision: expected ${sha}, actual ${head}")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source}" status --porcelain --untracked-files=normal
        RESULT_VARIABLE status OUTPUT_VARIABLE changes OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT "${status}" STREQUAL "0" OR NOT "${changes}" STREQUAL "")
        message(FATAL_ERROR "The pinned ${name} checkout is modified; record a reviewed patch before admission")
    endif()
endfunction()


# EN: Verify the three source snapshots selected by upstream bgfx.cmake
# bde764c. The caller is external/graphics; no downloads or system SDK lookup.
# RU: Проверить три версии из upstream bgfx.cmake bde764c.
# Вызывающий — external/graphics; без загрузки или поиска SDK системы.
function(fvm_check_bgfx_sources)
    find_package(Git QUIET)
    fvm_check_bgfx_source(bgfx 991098b5e9bd56d09c09c8d97ed144b098557d86
        include/bgfx/c99/bgfx.h "${CMAKE_CURRENT_SOURCE_DIR}")
    fvm_check_bgfx_source(bx 48c6256c69b6e365357ff5d7c05dbafe91ad7b9a
        include/bx/platform.h "${CMAKE_CURRENT_SOURCE_DIR}")
    fvm_check_bgfx_source(bimg 8ac8ecf85671fb4923bf8e4ca53c1af38563298a
        include/bimg/bimg.h "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()
