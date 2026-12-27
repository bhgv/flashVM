# Copyright (c) 2026 bhgv
# EN: Require vendored C99 interface files, not nested Git checkouts.
# RU: Требовать включённые файлы C99-интерфейса, а не вложенные Git checkout.


# EN: Check a single relative path within the source group.
# root is the graphics directory and relative is a required file.
# Missing files are fatal; local source edits remain allowed and no
# connection to a remote repository is attempted.
# RU: Проверить один относительный путь в группе исходников.
# root — каталог graphics, relative — обязательный файл.
# Отсутствие — ошибка; локальные правки допустимы, сетевых запросов нет.
function(fvm_require_graphics_source root relative)
    if(NOT EXISTS "${root}/${relative}" OR IS_DIRECTORY "${root}/${relative}")
        message(FATAL_ERROR
            "Missing bundled graphics source: ${relative}. Restore it from FlashVM sources.")
    endif()
endfunction()


# EN: Require the admission target's actual declarations and license records.
# No Git executable, source checkout history or installed SDK is required.
# The compile test validates the intended bgfx API version.
# RU: Проверить объявления и лицензии, необходимые цели проверки.
# Git, история checkout и установленный SDK не нужны.
# Версию API bgfx проверяет компиляция теста.
function(fvm_check_bgfx_sources)
    set(root "${CMAKE_CURRENT_SOURCE_DIR}")
    foreach(relative
            bgfx/upstream/include/bgfx/c99/bgfx.h
            bgfx/upstream/include/bgfx/defines.h
            bx/upstream/include/bx/platform.h
            bimg/upstream/include/bimg/bimg.h
            bgfx/upstream/LICENSE
            bx/upstream/LICENSE
            bimg/upstream/LICENSE
            bgfx/UPSTREAM.txt
            bx/UPSTREAM.txt
            bimg/UPSTREAM.txt)
        fvm_require_graphics_source("${root}" "${relative}")
    endforeach()
endfunction()
