# Copyright (c) 2027 bhgv
# EN: Exercise the real CAD module with no direct OCCT linkage in the host.
# RU: Проверить настоящий модуль CAD без прямой линковки хоста с OCCT.
if(FVM_BUILD_TESTS)
    add_executable(flashvm_tests_cad_module tests/native_module/cad_module.cpp)
    target_link_libraries(flashvm_tests_cad_module PRIVATE flashvm)
    if(TARGET modelio)
        target_link_libraries(flashvm_tests_cad_module PRIVATE modelio)
        target_compile_definitions(flashvm_tests_cad_module PRIVATE FVM_CAD_TEST_MODELIO=1)
    endif()
    add_dependencies(flashvm_tests_cad_module fvm_cad)
    add_test(NAME flashvm_tests_cad_module COMMAND flashvm_tests_cad_module "$<TARGET_FILE:fvm_cad>")
    set_tests_properties(flashvm_tests_cad_module PROPERTIES TIMEOUT 120)
    add_test(NAME flashvm_tests_cad_flange_generate
        COMMAND fvm_cad_flange "$<TARGET_FILE:fvm_cad>" "${CMAKE_CURRENT_BINARY_DIR}/cad-flange.obj")
    set_tests_properties(flashvm_tests_cad_flange_generate PROPERTIES TIMEOUT 120)
    find_package(PythonInterp QUIET)
    if(PYTHONINTERP_FOUND AND PYTHON_VERSION_MAJOR GREATER 2)
        add_test(NAME flashvm_tests_cad_flange_mesh
            COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/../ide/tests/check_cad_asset.py"
                "${CMAKE_CURRENT_BINARY_DIR}/cad-flange.obj")
        set_tests_properties(flashvm_tests_cad_flange_mesh PROPERTIES
            DEPENDS flashvm_tests_cad_flange_generate TIMEOUT 30)
    endif()
    if(FVM_TEST_NATIVE_AS3)
        fvm_native_as3_host(cad_compiler cad_compiler_target)
        set(cad_source "${PROJECT_SOURCE_DIR}/tests/native_module/CadNamespaceMovie.as")
        set(cad_movie "${PROJECT_BINARY_DIR}/CadNamespaceMovie.swf")
        add_custom_command(OUTPUT "${cad_movie}"
            COMMAND "${cad_compiler}" --air-swf-version 51 "${cad_movie}" "${cad_source}"
            DEPENDS "${cad_source}" ${cad_compiler_target} "${cad_compiler}" VERBATIM)
        add_custom_target(fvm_cad_namespace_movie DEPENDS "${cad_movie}")
        add_executable(flashvm_tests_cad_authored tests/native_module/cad_authored.cpp)
        target_link_libraries(flashvm_tests_cad_authored PRIVATE flashvm)
        add_dependencies(flashvm_tests_cad_authored fvm_cad fvm_cad_namespace_movie)
        add_test(NAME flashvm_tests_cad_authored COMMAND flashvm_tests_cad_authored
            "$<TARGET_FILE:fvm_cad>" "${cad_movie}")
        set_tests_properties(flashvm_tests_cad_authored PROPERTIES TIMEOUT 120)
    endif()
endif()
