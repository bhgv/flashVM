# Copyright (c) 2026 bhgv
# EN: Compile the selected Inferno shell and commands with the NC64 toolchain.
# RU: Сборка выбранных команд Inferno и sh компилятором NC64.

set(shell "${CMAKE_CURRENT_BINARY_DIR}/shell")
file(MAKE_DIRECTORY "${shell}/lib" "${shell}/sh")
set(shell_modules)
set(shell_source "${view}/shell.b")
add_custom_command(OUTPUT "${shell_source}"
    COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_shell.py"
        --source "${u}/appl/cmd/sh/sh.b" --output "${shell_source}"
    DEPENDS "${u}/appl/cmd/sh/sh.b" prepare_shell.py VERBATIM)
foreach(mapping "sh:appl/cmd/sh/sh" "sh/std:appl/cmd/sh/std" "lib/filepat:appl/lib/filepat"
                "lib/workdir:appl/lib/workdir" "echo:appl/cmd/echo" "cat:appl/cmd/cat"
                "cd:appl/cmd/cd" "ls:appl/cmd/ls" "pwd:appl/cmd/pwd")
    string(REPLACE ":" ";" parts "${mapping}")
    list(GET parts 0 module)
    list(GET parts 1 source)
    set(source "${u}/${source}.b")
    if(module STREQUAL "sh")
        set(source "${shell_source}")
    endif()
    add_custom_command(OUTPUT "${shell}/${module}.dis" "${shell}/${module}.sbl"
        COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -I "${root}/tools/limbo-bootstrap/upstream/module"
            -I "${root}/disVM/libraries" -o "${shell}/${module}.dis" "${source}"
        DEPENDS limbo_dis "${source}" ${module_headers} "${root}/disVM/libraries/shell-script.b"
            "${root}/tools/limbo-bootstrap/upstream/module/workdir.m" VERBATIM)
    list(APPEND shell_modules "${shell}/${module}.dis" "${shell}/${module}.sbl")
endforeach()
foreach(library arg bufio readdir string styxupload)
    add_custom_command(OUTPUT "${shell}/lib/${library}.dis" "${shell}/lib/${library}.sbl"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/${library}.dis" "${shell}/lib/${library}.dis"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/${library}.sbl" "${shell}/lib/${library}.sbl"
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${library}.dis" "${CMAKE_CURRENT_BINARY_DIR}/${library}.sbl" VERBATIM)
    list(APPEND shell_modules "${shell}/lib/${library}.dis" "${shell}/lib/${library}.sbl")
endforeach()
foreach(command edit mkdir)
    add_custom_command(OUTPUT "${shell}/${command}.dis" "${shell}/${command}.sbl"
        COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${shell}/${command}.dis"
            "${root}/disVM/libraries/${command}.b"
        DEPENDS limbo_dis "${root}/disVM/libraries/${command}.b" ${module_headers} VERBATIM)
    list(APPEND shell_modules "${shell}/${command}.dis" "${shell}/${command}.sbl")
endforeach()
add_custom_command(OUTPUT "${shell}/mount.dis" "${shell}/mount.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${shell}/mount.dis"
        "${root}/disVM/libraries/mount-volume.b"
    DEPENDS limbo_dis "${root}/disVM/libraries/mount-volume.b" ${module_headers}
        "${root}/disVM/module/vfsnative.m" VERBATIM)
list(APPEND shell_modules "${shell}/mount.dis" "${shell}/mount.sbl")
add_custom_command(OUTPUT "${shell}/styxput.dis" "${shell}/styxput.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${shell}/styxput.dis"
        "${root}/disVM/libraries/styxput.b"
    DEPENDS limbo_dis "${root}/disVM/libraries/styxput.b" ${module_headers}
        "${root}/disVM/module/styxupload.m" VERBATIM)
list(APPEND shell_modules "${shell}/styxput.dis" "${shell}/styxput.sbl")
add_custom_target(disvm_shell_modules ALL DEPENDS ${shell_modules})
add_dependencies(disvm_shell_modules disvm_native_modules)
add_dependencies(disvm disvm_shell_modules)
if(DVM_RUNTIME_EDITOR)
    add_dependencies(disvm-editor disvm_shell_modules)
endif()
