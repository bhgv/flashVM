# Copyright (c) 2026 bhgv
# EN: Compile the selected Inferno shell and commands with the NC64 toolchain.
# RU: Сборка выбранных команд Inferno и sh компилятором NC64.

set(shell "${CMAKE_CURRENT_BINARY_DIR}/shell")
file(MAKE_DIRECTORY "${shell}/lib" "${shell}/sh")
set(shell_modules)
foreach(mapping "sh:appl/cmd/sh/sh" "sh/std:appl/cmd/sh/std" "lib/filepat:appl/lib/filepat"
                "lib/workdir:appl/lib/workdir" "echo:appl/cmd/echo" "cat:appl/cmd/cat"
                "cd:appl/cmd/cd" "ls:appl/cmd/ls" "pwd:appl/cmd/pwd")
    string(REPLACE ":" ";" parts "${mapping}")
    list(GET parts 0 module)
    list(GET parts 1 source)
    add_custom_command(OUTPUT "${shell}/${module}.dis" "${shell}/${module}.sbl"
        COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -I "${root}/tools/limbo-bootstrap/upstream/module"
            -o "${shell}/${module}.dis" "${u}/${source}.b"
        DEPENDS limbo_dis "${u}/${source}.b" ${module_headers}
            "${root}/tools/limbo-bootstrap/upstream/module/workdir.m" VERBATIM)
    list(APPEND shell_modules "${shell}/${module}.dis" "${shell}/${module}.sbl")
endforeach()
foreach(library arg bufio readdir string)
    add_custom_command(OUTPUT "${shell}/lib/${library}.dis" "${shell}/lib/${library}.sbl"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/${library}.dis" "${shell}/lib/${library}.dis"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/${library}.sbl" "${shell}/lib/${library}.sbl"
        DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${library}.dis" "${CMAKE_CURRENT_BINARY_DIR}/${library}.sbl" VERBATIM)
    list(APPEND shell_modules "${shell}/lib/${library}.dis" "${shell}/lib/${library}.sbl")
endforeach()
add_custom_target(disvm_shell_modules ALL DEPENDS ${shell_modules})
add_dependencies(disvm_shell_modules disvm_native_modules)
add_dependencies(disvm disvm_shell_modules)
if(DVM_RUNTIME_EDITOR)
    add_dependencies(disvm-editor disvm_shell_modules)
endif()
