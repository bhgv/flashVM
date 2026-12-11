# Copyright (c) 2026 bhgv
# EN: Build the vendored PCRE2 16-bit compiler and interpreter.
# RU: Собрать встроенный 16-битный компилятор и интерпретатор PCRE2.
set(FVM_PCRE2_SOURCES
    upstream/pcre2_auto_possess.c
    upstream/pcre2_chkdint.c
    upstream/pcre2_compile.c
    upstream/pcre2_compile_cgroup.c
    upstream/pcre2_compile_class.c
    upstream/pcre2_config.c
    upstream/pcre2_context.c
    upstream/pcre2_error.c
    upstream/pcre2_extuni.c
    upstream/pcre2_find_bracket.c
    upstream/pcre2_maketables.c
    upstream/pcre2_match.c
    upstream/pcre2_match_data.c
    upstream/pcre2_newline.c
    upstream/pcre2_ord2utf.c
    upstream/pcre2_pattern_info.c
    upstream/pcre2_script_run.c
    upstream/pcre2_string_utils.c
    upstream/pcre2_study.c
    upstream/pcre2_tables.c
    upstream/pcre2_ucd.c
    upstream/pcre2_valid_utf.c
    upstream/pcre2_xclass.c
)
configure_file(upstream/config.h.generic config.h COPYONLY)
configure_file(upstream/pcre2.h.generic pcre2.h COPYONLY)
configure_file(upstream/pcre2_chartables.c.dist pcre2_chartables.c COPYONLY)
add_library(fvm_pcre2 OBJECT ${FVM_PCRE2_SOURCES} "${CMAKE_CURRENT_BINARY_DIR}/pcre2_chartables.c")
set_target_properties(fvm_pcre2 PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
target_include_directories(fvm_pcre2 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" upstream)
target_compile_definitions(fvm_pcre2 PRIVATE PCRE2_STATIC
        PCRE2_CODE_UNIT_WIDTH=16 HAVE_CONFIG_H=1 SUPPORT_UNICODE=1
        HAVE_INTTYPES_H=1 HAVE_STDINT_H=1 HAVE_MEMMOVE=1)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fvm_pcre2 PRIVATE -Wno-overlength-strings)
endif()
