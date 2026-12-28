# Copyright (c) 2026 bhgv
# EN: Only the SDK wrapper and upstream codec use C99; the VM-facing declaration is C90.
# RU: Только обёртка SDK и кодек upstream используют C99; интерфейс VM совместим с C90.
add_library(fvm_lzma_objects OBJECT upstream/LzmaDec.c upstream/LzmaEnc.c
    upstream/LzFind.c upstream/CpuArch.c decode.c encode.c)
target_compile_definitions(fvm_lzma_objects PRIVATE Z7_ST)
set_target_properties(fvm_lzma_objects PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(fvm_lzma_objects PRIVATE upstream "${PROJECT_SOURCE_DIR}/include")
