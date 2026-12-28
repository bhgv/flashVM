# Copyright (c) 2026 bhgv
# EN: Standalone C99 model exchange library and optional native test.
# RU: Автономная C99 библиотека обмена моделями и необязательный нативный тест.
cmake_minimum_required(VERSION 3.10)
project(ModelIO LANGUAGES C)
option(MODELIO_BUILD_TESTS "Build standalone model exchange tests" ON)
add_library(modelio STATIC
    src/stl.c src/stl_binary.c src/stl_ascii_read.c src/stl_ascii_write.c
    src/text_decimal.c src/obj_read.c src/obj_write.c)
set_target_properties(modelio PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_include_directories(modelio PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
if(NOT WIN32)
    target_link_libraries(modelio PUBLIC m)
endif()
if(MODELIO_BUILD_TESTS)
    enable_testing()
    add_executable(modelio_stl_test tests/stl_test.c)
    set_target_properties(modelio_stl_test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(modelio_stl_test PRIVATE modelio)
    add_test(NAME modelio_stl_test COMMAND modelio_stl_test)
    add_executable(modelio_obj_test tests/obj_test.c)
    set_target_properties(modelio_obj_test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(modelio_obj_test PRIVATE modelio)
    add_test(NAME modelio_obj_test COMMAND modelio_obj_test)
    add_executable(modelio_obj_example examples/obj_roundtrip/main.c)
    set_target_properties(modelio_obj_example PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_link_libraries(modelio_obj_example PRIVATE modelio)
    add_test(NAME modelio_obj_example COMMAND modelio_obj_example)
endif()
