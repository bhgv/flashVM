# Copyright (c) 2026 bhgv
# EN: Build deployable compiler-service examples without archived test targets.
# RU: Сборка поставляемых примеров сервиса компиляции без архивных тестовых целей.

if(DVM_RUNTIME_COMPILER)
    # EN/RU: Stage the SDK beside the build runtime just as in installed packages.
    # Разместить SDK рядом с runtime дерева сборки как и в установленном пакете.
    set(compiler_sdk "${CMAKE_CURRENT_BINARY_DIR}/include/limbo")
    file(MAKE_DIRECTORY "${compiler_sdk}")
    foreach(headers "${root}/tools/limbo-bootstrap/upstream/module" "${u}/module"
                    "${root}/disVM/module" "${root}/disVM/broker"
                    "${root}/ide/dis" "${root}/ide/dis/bridge" "${root}/ide/dis/app")
        file(GLOB compiler_interfaces "${headers}/*.m")
        foreach(interface IN LISTS compiler_interfaces)
            get_filename_component(name "${interface}" NAME)
            configure_file("${interface}" "${compiler_sdk}/${name}" COPYONLY)
        endforeach()
    endforeach()
    set(compiler_examples)
    foreach(example compiler-service build-panel artifact-export)
        set(source "${root}/ide/dis/examples/${example}/main.b")
        set(product "${CMAKE_CURRENT_BINARY_DIR}/${example}.dis")
        add_custom_command(OUTPUT "${product}" "${CMAKE_CURRENT_BINARY_DIR}/${example}.sbl"
            COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${product}" "${source}"
            DEPENDS limbo_dis "${source}" ${module_headers} VERBATIM)
        add_custom_target(disvm_${example} ALL DEPENDS "${product}")
        list(APPEND compiler_examples "${product}")
    endforeach()
    add_custom_target(disvm_compiler_examples ALL DEPENDS ${compiler_examples})
    add_dependencies(disvm_compiler_examples disvm_native_modules)
    add_dependencies(disvm disvm_compiler_examples)
    if(DVM_RUNTIME_EDITOR)
        add_dependencies(disvm-editor disvm_compiler_examples)
    endif()
endif()
