# Copyright (c) 2026 bhgv
# EN: Supported native compiler tutorials and complete desktop build workflow.
# RU: Поддерживаемые native-примеры компиляции и полный путь сборки в desktop.

if(DVM_RUNTIME_TESTS AND DVM_RUNTIME_COMPILER)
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
    endforeach()
endif()
