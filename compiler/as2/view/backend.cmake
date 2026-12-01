# Copyright (c) 2026 bhgv
# EN: Generate and build the AVM1 View parser and FIR emitter once per build.
# RU: Сгенерировать и собрать анализатор AVM1 View и генератор FIR один раз.
include_guard(GLOBAL)
set(COCOR_ROOT "" CACHE PATH "Explicit Coco/R SDK root with frames/")
set(COCOR_EXECUTABLE "" CACHE FILEPATH "Host Coco/R executable")
if(NOT EXISTS "${COCOR_EXECUTABLE}" OR NOT EXISTS "${COCOR_ROOT}/frames/scan_c.frm")
  message(FATAL_ERROR "Supply COCOR_ROOT and COCOR_EXECUTABLE")
endif()
set(view_source "${CMAKE_CURRENT_LIST_DIR}")
set(view_generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(view_generator "${view_source}/../frontend/run_cocor.cmake")
file(MAKE_DIRECTORY "${view_generated}")
add_custom_command(OUTPUT "${view_generated}/viewp.c" "${view_generated}/views.c"
  "${view_generated}/viewp.h" "${view_generated}/views.h" "${view_generated}/viewc.h" "${view_generated}/viewe.h"
  COMMAND ${CMAKE_COMMAND} -E copy "${view_source}/view.atg" "${view_generated}/view.atg"
  COMMAND ${CMAKE_COMMAND} "-DCOCOR_EXECUTABLE=${COCOR_EXECUTABLE}" "-DCOCOR_ROOT=${COCOR_ROOT}"
    -DGRAMMAR=view -P "${view_generator}"
  WORKING_DIRECTORY "${view_generated}"
  DEPENDS "${view_source}/view.atg" "${view_generator}" "${COCOR_EXECUTABLE}"
    "${COCOR_ROOT}/frames/scan_c.frm" "${COCOR_ROOT}/frames/scan_h.frm"
    "${COCOR_ROOT}/frames/parser_c.frm" "${COCOR_ROOT}/frames/parser_h.frm" VERBATIM)
set_source_files_properties("${view_generated}/viewp.c" "${view_generated}/views.c"
  PROPERTIES HEADER_FILE_ONLY TRUE)
add_library(avm1_view_backend OBJECT
  "${view_source}/emit.c" "${view_source}/parser.c" "${view_source}/scanner.c"
  "${view_generated}/viewp.c" "${view_generated}/views.c")
set_target_properties(avm1_view_backend PROPERTIES
  C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_include_directories(avm1_view_backend PRIVATE "${view_generated}" "${view_source}")

# Isolate the generated globals from both dialect frontends.
target_compile_definitions(avm1_view_backend PRIVATE CUSTOM_BUFF
  Custom_Error=view_Custom_Error GenError=view_GenError Parse=view_Parse
  SemError=view_SemError Successful=view_Successful SynError=view_SynError
  S_Col=view_S_Col S_CurrLine=view_S_CurrLine S_CurrentCh=view_S_CurrentCh
  S_Get=view_S_Get S_GetName=view_S_GetName S_GetString=view_S_GetString
  S_Len=view_S_Len S_Line=view_S_Line S_LineStart=view_S_LineStart
  S_NextCol=view_S_NextCol S_NextLen=view_S_NextLen S_NextLine=view_S_NextLine
  S_NextPos=view_S_NextPos S_Pos=view_S_Pos S_Reset=view_S_Reset S_src=view_S_src)
