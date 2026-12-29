# Copyright (c) 2026 bhgv
# EN: Convert the pinned exp2cxx complex identifier pool to a portable char
# initializer, avoiding MSVC C2026 without changing any packed table offsets.
# RU: Выпустить хранилище имён exp2cxx как массив char, чтобы избежать C2026
# в MSVC и сохранить все смещения упакованной таблицы.

# EN: Transform the named source variable in the caller's scope. The pinned
# generator emits ASCII identifiers separated by three-digit octal NULs.
# RU: Изменить указанную переменную вызывающего кода. Генератор выпускает
# идентификаторы ASCII, разделённые восьмеричными нулями из трёх цифр.
function(fvm_stepcode_expand_names source)
    set(text "${${source}}")
    set(marker "\n    \"")
    string(FIND "${text}" "${marker}" first REVERSE)
    string(FIND "${text}" "\"\n};" last REVERSE)
    if(first LESS 0 OR last LESS first)
        message(FATAL_ERROR "Missing STEPcode complex name pool")
    endif()
    string(LENGTH "${marker}" skip)
    math(EXPR first "${first} + ${skip}")
    math(EXPR length "${last} - ${first}")
    string(SUBSTRING "${text}" ${first} ${length} encoded)
    if(encoded MATCHES "[|]")
        message(FATAL_ERROR "Unexpected STEPcode complex name delimiter")
    endif()
    string(REPLACE "\\000" "|" names "${encoded}")
    if(names MATCHES "[^A-Za-z0-9_|]" OR NOT names MATCHES "^[|]" OR NOT names MATCHES "[|]$")
        message(FATAL_ERROR "Unexpected STEPcode complex identifier encoding")
    endif()
    string(LENGTH "${names}" bytes)
    math(EXPR capacity "${bytes} + 1")
    string(FIND "${text}" "char strings[${capacity}];" field)
    if(field LESS 0)
        message(FATAL_ERROR "STEPcode complex name pool size mismatch")
    endif()
    # EN: Keep the implicit final C string terminator in addition to the last separator.
    # RU: После последнего разделителя сохранить и неявный завершающий ноль строки C.
    string(REGEX REPLACE "([A-Za-z0-9_])" "'\\1'," initializers "${names}")
    string(REPLACE "|" "0,\n        " initializers "${initializers}")
    string(REPLACE "\"${encoded}\"" "{ ${initializers}0 }" text "${text}")
    set("${source}" "${text}" PARENT_SCOPE)
endfunction()

# EN: Also support the separate C++ output path without modifying the raw file.
# RU: Подготовить и отдельный вариант C++ без изменения исходного файла.
if(DEFINED FVM_SC_COMPLEX_INPUT AND DEFINED FVM_SC_COMPLEX_OUTPUT)
    file(READ "${FVM_SC_COMPLEX_INPUT}" complex_source)
    fvm_stepcode_expand_names(complex_source)
    file(WRITE "${FVM_SC_COMPLEX_OUTPUT}" "${complex_source}")
endif()
