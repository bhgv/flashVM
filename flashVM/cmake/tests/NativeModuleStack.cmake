# Copyright (c) 2027 bhgv
# EN: Test stateful stack exports from a separately linked module.
# RU: Проверить экспорты стека с состоянием в независимой библиотеке.
if(FVM_BUILD_TESTS AND (WIN32 OR UNIX))
    add_library(fvm_native_module_stack_fixture MODULE tests/native_module/stack_v2.c)
    target_include_directories(fvm_native_module_stack_fixture PRIVATE "${PROJECT_SOURCE_DIR}/include")
    set_target_properties(fvm_native_module_stack_fixture PROPERTIES C_VISIBILITY_PRESET hidden)
    foreach(kind host avm2)
        set(test flashvm_tests_native_module_stack_${kind})
        if(kind STREQUAL "host")
            add_executable(${test} tests/native_module/stack_host.c)
        else()
            add_executable(${test} tests/native_module/stack_avm2.cpp)
        endif()
        target_link_libraries(${test} PRIVATE flashvm)
        add_dependencies(${test} fvm_native_module_stack_fixture)
        add_test(NAME ${test} COMMAND ${test} "$<TARGET_FILE:fvm_native_module_stack_fixture>")
        set_tests_properties(${test} PROPERTIES TIMEOUT 60)
    endforeach()
endif()

# EN: Namespaced V1 exports, malformed descriptors and linked leased methods.
# RU: Экспорты V1 в объекте, неверные дескрипторы и встроенные lease-методы.
if(FVM_BUILD_TESTS AND (WIN32 OR UNIX))
    foreach(kind valid duplicate proto)
        set(module fvm_native_object_${kind})
        add_library(${module} MODULE tests/native_module/object_v1.c)
        target_include_directories(${module} PRIVATE "${PROJECT_SOURCE_DIR}/include")
        set_target_properties(${module} PROPERTIES C_VISIBILITY_PRESET hidden)
        if(kind STREQUAL "duplicate")
            target_compile_definitions(${module} PRIVATE FVM_TEST_DUPLICATE)
        elseif(kind STREQUAL "proto")
            target_compile_definitions(${module} PRIVATE FVM_TEST_PROTO)
        endif()
    endforeach()
    add_executable(flashvm_tests_native_module_object tests/native_module/object_host.cpp)
    target_link_libraries(flashvm_tests_native_module_object PRIVATE flashvm)
    add_dependencies(flashvm_tests_native_module_object fvm_native_object_valid fvm_native_object_duplicate fvm_native_object_proto)
    add_test(NAME flashvm_tests_native_module_object COMMAND flashvm_tests_native_module_object
        "$<TARGET_FILE:fvm_native_object_valid>" "$<TARGET_FILE:fvm_native_object_duplicate>" "$<TARGET_FILE:fvm_native_object_proto>")
    set_tests_properties(flashvm_tests_native_module_object PROPERTIES TIMEOUT 60)
endif()

# EN: Sweep allocation boundaries with the static VM allocator interposed.
# RU: Проверить границы отказа при подмене аллокатора статической ВМ.
if(TARGET fvm_native_object_valid AND NOT FVM_PLAYER_HOST_SHARED AND NOT WIN32)
    add_executable(flashvm_tests_native_module_object_allocation tests/native_module/object_allocation.cpp)
    target_link_libraries(flashvm_tests_native_module_object_allocation PRIVATE flashvm)
    add_dependencies(flashvm_tests_native_module_object_allocation fvm_native_object_valid)
    add_test(NAME flashvm_tests_native_module_object_allocation COMMAND flashvm_tests_native_module_object_allocation
        "$<TARGET_FILE:fvm_native_object_valid>")
    set_tests_properties(flashvm_tests_native_module_object_allocation PROPERTIES TIMEOUT 120)
endif()
