# Copyright (c) 2026 bhgv
# EN: Connect the Coco/R frontend and retained NC64 semantic backend.
# RU: Подключение фронтенда Coco/R и сохранённого семантического генератора NC64.

if(NOT COCOR_ROOT AND NOT COCOR_EXECUTABLE)
    set(COCOR_ROOT "${root}/tools/coco-r-C/upstream")
    set(COCOR_C_TARGET limbo-cocor-c)
    set(LIMBO_COCOR_TARGET ${COCOR_C_TARGET})
    add_subdirectory("${root}/tools/coco-r-C" limbo-cocor)
    unset(COCOR_C_TARGET)
endif()
add_subdirectory("${root}/compiler/limbo" own-limbo EXCLUDE_FROM_ALL)
