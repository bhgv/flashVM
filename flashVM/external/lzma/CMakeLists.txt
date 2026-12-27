# Copyright (c) 2026 bhgv
# EN: Only the upstream decoder uses C99; the VM-facing declaration is C90.
# RU: Только декодер upstream использует C99; интерфейс VM совместим с C90.
add_library(fvm_lzma_objects OBJECT upstream/LzmaDec.c decode.c)
set_target_properties(fvm_lzma_objects PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(fvm_lzma_objects PRIVATE upstream "${PROJECT_SOURCE_DIR}/include")
