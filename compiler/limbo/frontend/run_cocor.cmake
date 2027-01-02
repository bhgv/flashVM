# Copyright (c) 2026 bhgv
# EN: Run the Coco/R generator and preserve both generated and upstream notices.
# RU: Запуск Coco/R с сохранением уведомлений проекта и upstream.
# Check exit status, diagnostics and outputs; never rely on an old generated file.
foreach(required COCOR_EXECUTABLE COCOR_ROOT GRAMMAR)
  if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
    message(FATAL_ERROR "Missing ${required} for Coco/R generation")
  endif()
endforeach()
if(NOT DEFINED COCOR_GENERATED_YEAR)
  set(COCOR_GENERATED_YEAR 2026)
endif()
set(outputs "${GRAMMAR}p.c" "${GRAMMAR}s.c" "${GRAMMAR}p.h"
            "${GRAMMAR}s.h" "${GRAMMAR}c.h" "${GRAMMAR}e.h")
# Never reuse a previous successful generation after this invocation fails.
file(REMOVE ${outputs})
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env "CRFRAMES=${COCOR_ROOT}/frames"
          "${COCOR_EXECUTABLE}" "${GRAMMAR}.atg"
  RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
string(TOLOWER "${output}\n${error}" diagnostics)
if(NOT status EQUAL 0 OR diagnostics MATCHES "\\(e[0-9]+\\)|ll\\(1\\) error|not ll\\(1\\)")
  message(FATAL_ERROR "Coco/R failed (${status}):\n${output}\n${error}")
endif()
foreach(path IN LISTS outputs)
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Coco/R did not generate ${path}:\n${output}\n${error}")
  endif()
  file(READ "${path}" generated_source)
  file(WRITE "${path}" "/* Copyright (c) ${COCOR_GENERATED_YEAR} bhgv */\n${generated_source}")
endforeach()
message(STATUS "Coco/R ${GRAMMAR}: ${output}${error}")
