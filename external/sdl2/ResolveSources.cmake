# Copyright (c) 2026 bhgv
# EN: Resolve the initialized SDL2 submodule or cache its matching release sources.
# RU: Использовать инициализированный подмодуль SDL2 или кэш его исходного выпуска.
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/ResolveSources.cmake")


# EN: Return the pinned SDL2 source path through output in the caller's scope.
# RU: Вернуть путь к закреплённым исходникам SDL2 через output в вызывающую область.
function(fvm_resolve_sdl2_sources output)
    # release-2.32.10 is the same commit as the external/sdl2/upstream gitlink.
    fvm_resolve_sources(source SDL2-2.32.10
        "https://www.libsdl.org/release/SDL2-2.32.10.tar.gz"
        "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165"
        "https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz")
    set("${output}" "${source}" PARENT_SCOPE)
endfunction()
