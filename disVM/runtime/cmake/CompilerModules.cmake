# Copyright (c) 2026 bhgv
# EN: Build deployable compiler-service examples without archived test targets.
# RU: Сборка поставляемых примеров сервиса компиляции без архивных тестовых целей.

# EN/RU: Stage the SDK beside the build runtime just as in installed packages.
# Разместить SDK рядом с runtime дерева сборки как и в установленном пакете.
set(compiler_sdk "${CMAKE_CURRENT_BINARY_DIR}/include/limbo")
file(MAKE_DIRECTORY "${compiler_sdk}")
set(compiler_sdk_inputs)
foreach(headers "${root}/tools/limbo-bootstrap/upstream/module" "${u}/module"
                "${root}/disVM/module" "${root}/disVM/broker"
                "${root}/ide/dis" "${root}/ide/dis/bridge" "${root}/ide/dis/app")
    file(GLOB compiler_interfaces "${headers}/*.m")
    foreach(interface IN LISTS compiler_interfaces)
        get_filename_component(name "${interface}" NAME)
        configure_file("${interface}" "${compiler_sdk}/${name}" COPYONLY)
        list(APPEND compiler_sdk_inputs "${interface}")
    endforeach()
endforeach()
set(compiler_sdk_image "${CMAKE_CURRENT_BINARY_DIR}/native/compiler-sdk.inc")
add_custom_command(OUTPUT "${compiler_sdk_image}"
    COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/embed_compiler_sdk.py"
        --output "${compiler_sdk_image}" ${compiler_sdk_inputs}
    DEPENDS embed_compiler_sdk.py ${compiler_sdk_inputs} VERBATIM)
target_sources(disvm PRIVATE compiler_sdk.c "${compiler_sdk_image}")
set_source_files_properties(compiler_sdk.c PROPERTIES OBJECT_DEPENDS "${compiler_sdk_image}")

if(DVM_RUNTIME_COMPILER)
    set(compiler_examples)
    foreach(example compiler-service build-panel artifact-export as3-project as3-inheritance as3-target)
        set(source "${root}/ide/dis/examples/${example}/main.b")
        set(product "${CMAKE_CURRENT_BINARY_DIR}/${example}.dis")
        add_custom_command(OUTPUT "${product}" "${CMAKE_CURRENT_BINARY_DIR}/${example}.sbl"
            COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${product}" "${source}"
            DEPENDS limbo_dis "${source}" ${module_headers} VERBATIM)
        add_custom_target(disvm_${example} ALL DEPENDS "${product}")
        list(APPEND compiler_examples "${product}")
    endforeach()
    set(desktop_as3_source "${root}/ide/as3/build.b")
    set(desktop_as3_builder "${CMAKE_CURRENT_BINARY_DIR}/desktop-as3-build.dis")
    add_custom_command(OUTPUT "${desktop_as3_builder}" "${CMAKE_CURRENT_BINARY_DIR}/desktop-as3-build.sbl"
        COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${desktop_as3_builder}" "${desktop_as3_source}"
        DEPENDS limbo_dis "${desktop_as3_source}" ${module_headers} VERBATIM)
    list(APPEND compiler_examples "${desktop_as3_builder}")
    add_custom_target(disvm_compiler_examples ALL DEPENDS ${compiler_examples})
    add_dependencies(disvm_compiler_examples disvm_native_modules)
    add_dependencies(disvm disvm_compiler_examples)
endif()
