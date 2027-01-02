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
endif()
