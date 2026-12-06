# Copyright (c) 2026 bhgv
# EN: Build ActionScript output against the pinned Coco/R grammar and table frontend.
# RU: Собрать выход ActionScript на закреплённом фронтенде и таблицах Coco/R.
cmake_minimum_required(VERSION 3.10)
project(coco_r_as C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(upstream "${CMAKE_CURRENT_SOURCE_DIR}/../coco-r-limbo/upstream/sources")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/runtime.as.in" runtime)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS runtime.as.in)
string(REPLACE "\\" "\\\\" runtime "${runtime}")
string(REPLACE "\"" "\\\"" runtime "${runtime}")
string(REPLACE "\n" "\\n\"\n\"" runtime "${runtime}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/runtime.h" "static const char as_runtime[] = \"${runtime}\";\n")
add_executable(cocor-as main.c emit.c tables.c
    "${upstream}/cra.c" "${upstream}/crp.c" "${upstream}/crs.c" "${upstream}/crt.c"
    "${upstream}/crx.c" "${upstream}/crf.c" "${upstream}/collect.c" "${upstream}/set.c")
target_include_directories(cocor-as PRIVATE "${upstream}" "${CMAKE_CURRENT_BINARY_DIR}")

include(CTest)
if(BUILD_TESTING)
    find_program(COCOR_AS_NODE node)
    if(COCOR_AS_NODE)
        add_test(NAME cocor_as_generation COMMAND "${COCOR_AS_NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.js"
            $<TARGET_FILE:cocor-as> "${CMAKE_CURRENT_SOURCE_DIR}/examples/bindings.atg")
    endif()
endif()
