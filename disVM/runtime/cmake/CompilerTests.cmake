# Copyright (c) 2026 bhgv
# EN: Supported native compiler tutorials and complete desktop build workflow.
# RU: Поддерживаемые native-примеры компиляции и полный путь сборки в desktop.

if(DVM_RUNTIME_TESTS AND DVM_RUNTIME_COMPILER)
    set(wide_as3_source "${root}/ide/dis/tests/large_as3_project.b")
    set(wide_as3_image "${CMAKE_CURRENT_BINARY_DIR}/large-as3-project.dis")
    add_custom_command(OUTPUT "${wide_as3_image}"
        COMMAND "$<TARGET_FILE:limbo_dis>" ${includes} -o "${wide_as3_image}" "${wide_as3_source}"
        DEPENDS limbo_dis "${wide_as3_source}" ${module_headers} VERBATIM)
    add_custom_target(disvm_wide_as3_fixture DEPENDS "${wide_as3_image}")
    add_dependencies(disvm_compiler_examples disvm_wide_as3_fixture)
    foreach(mode jit interpreter)
        set(dispatch --jit)
        if(mode STREQUAL "interpreter")
            set(dispatch --no-jit)
        endif()
        add_test(NAME disvm_compiler_examples_${mode} COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_compiler_examples.py"
            "$<TARGET_FILE:disvm>" "${CMAKE_CURRENT_BINARY_DIR}" "${dispatch}")
        set_tests_properties(disvm_compiler_examples_${mode} PROPERTIES TIMEOUT 150 LABELS "native;compiler")
        add_test(NAME disvm_as3_project_${mode} COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_as3_project.py" "$<TARGET_FILE:disvm>"
            "${root}/flashVM/tests/fixtures/avm2/project" "${dispatch}")
        set_tests_properties(disvm_as3_project_${mode} PROPERTIES TIMEOUT 90 LABELS "native;compiler;avm2")
        add_test(NAME disvm_wide_as3_project_${mode} COMMAND "$<TARGET_FILE:disvm>"
            --native-spawn "${dispatch}" "${wide_as3_image}")
        set_tests_properties(disvm_wide_as3_project_${mode} PROPERTIES TIMEOUT 20 LABELS "native;compiler;avm2")
    endforeach()
endif()
