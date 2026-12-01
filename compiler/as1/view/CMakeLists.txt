# Copyright (c) 2026 bhgv
# EN: Build the AS1 executable profile using the shared AVM1 emitter.
# RU: Собрать исполняемый профиль AS1 с общим генератором кода AVM1.
include("${AS1_AVM1_VIEW_ROOT}/backend.cmake")

add_executable(as1_viewc
  "${AS1_AVM1_VIEW_ROOT}/main.c" "${AS1_AVM1_VIEW_ROOT}/compile.c"
  $<TARGET_OBJECTS:avm1_view_backend>)
set_target_properties(as1_viewc PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_definitions(as1_viewc PRIVATE AVM1_VIEW_AS1)
target_link_libraries(as1_viewc PRIVATE as1_frontend)
