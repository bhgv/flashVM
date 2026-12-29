# Copyright (c) 2026 bhgv
# EN: Check every generated character and both final NULs beyond 64 KiB.
# RU: Сверить каждый символ и оба завершающих нуля в таблице больше 64 КиБ.
cmake_minimum_required(VERSION 3.10)
include("${CMAKE_CURRENT_LIST_DIR}/../ComplexNames.cmake")
set(encoded "A_0z\\000")
set(expected "'A','_','0','z',0,\n        ")
foreach(index RANGE 1 14)
    string(APPEND encoded "${encoded}")
    string(APPEND expected "${expected}")
endforeach()
# EN: First separator + 16384 names of 5 bytes + implicit string terminator.
# RU: Первый разделитель + 16384 имени по 5 байт + неявный ноль строки.
set(prefix "char strings[81922];\n    ")
set(raw "${prefix}\"\\000${encoded}\"\n};")
fvm_stepcode_expand_names(raw)
set(oracle "${prefix}{ 0,\n        ${expected}0 }\n};")
if(NOT raw STREQUAL oracle)
    message(FATAL_ERROR "Unexpected STEPcode complex initializer")
endif()
