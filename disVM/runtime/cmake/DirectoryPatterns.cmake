# Copyright (c) 2027 bhgv
# EN: Generate the directory filter parser using the configured Limbo Coco/R SDK.
# RU: Сгенерировать парсер масок каталога тем же Coco/R SDK, что и Limbo.
set(dirpattern_generator "${COCOR_EXECUTABLE}")
if(TARGET "${LIMBO_COCOR_TARGET}")
    set(dirpattern_generator "$<TARGET_FILE:${LIMBO_COCOR_TARGET}>")
endif()
set(pattern_root "${CMAKE_CURRENT_SOURCE_DIR}/dirrank")
set(pattern_generated "${view}/dirpattern")
set(pattern_runner "${root}/compiler/limbo/frontend/run_cocor.cmake")
file(MAKE_DIRECTORY "${pattern_generated}")
set(pattern_outputs dirpatp.c dirpats.c dirpatp.h dirpats.h dirpatc.h dirpate.h)
foreach(output IN LISTS pattern_outputs)
    list(APPEND pattern_paths "${pattern_generated}/${output}")
endforeach()
add_custom_command(OUTPUT ${pattern_paths}
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${pattern_root}/dirpat.atg" dirpat.atg
    COMMAND "${CMAKE_COMMAND}" "-DCOCOR_EXECUTABLE=${dirpattern_generator}"
        "-DCOCOR_ROOT=${COCOR_ROOT}" -DGRAMMAR=dirpat -DCOCOR_GENERATED_YEAR=2027 -P "${pattern_runner}"
    WORKING_DIRECTORY "${pattern_generated}"
    DEPENDS "${pattern_root}/dirpat.atg" "${pattern_runner}" "${dirpattern_generator}"
        "${COCOR_ROOT}/frames/scan_c.frm" "${COCOR_ROOT}/frames/scan_h.frm"
        "${COCOR_ROOT}/frames/parser_c.frm" "${COCOR_ROOT}/frames/parser_h.frm"
    VERBATIM)
set_source_files_properties(${pattern_paths} PROPERTIES HEADER_FILE_ONLY TRUE)
add_library(disvm_directory_pattern STATIC dirrank/pattern.c dirrank/pattern_cocor.c ${pattern_paths})
target_include_directories(disvm_directory_pattern PRIVATE "${pattern_generated}")
target_compile_definitions(disvm_directory_pattern PRIVATE CUSTOM_BUFF
    GenError=dirpattern_GenError Parse=dirpattern_Parse SemError=dirpattern_SemError
    Successful=dirpattern_Successful SynError=dirpattern_SynError
    S_Col=dirpattern_S_Col S_CurrLine=dirpattern_S_CurrLine S_CurrentCh=dirpattern_S_CurrentCh
    S_Get=dirpattern_S_Get S_GetName=dirpattern_S_GetName S_GetString=dirpattern_S_GetString
    S_Len=dirpattern_S_Len S_Line=dirpattern_S_Line S_LineStart=dirpattern_S_LineStart
    S_NextCol=dirpattern_S_NextCol S_NextLen=dirpattern_S_NextLen S_NextLine=dirpattern_S_NextLine
    S_NextPos=dirpattern_S_NextPos S_Pos=dirpattern_S_Pos S_Reset=dirpattern_S_Reset S_src=dirpattern_S_src)
target_link_libraries(disvm_directory_pattern PRIVATE Threads::Threads)
target_link_libraries(disvm PRIVATE disvm_directory_pattern)

# EN: Import Sys FD from the same generated ABI as other directory calls.
# RU: Использовать Sys FD того же сгенерированного ABI, что и у каталога.
add_custom_command(OUTPUT "${view}/dirrank_decl.h" "${view}/dirrank_table.h"
    COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_proxyhost.py"
        --module Dirrank --compiler "$<TARGET_FILE:limbo_dis>"
        --interface "${root}/disVM/module/dirrank.m" --output "${view}"
    DEPENDS limbo_dis prepare_proxyhost.py "${root}/disVM/module/dirrank.m" "${u}/module/sys.m" VERBATIM)
add_custom_target(disvm_dirrank_sources DEPENDS "${view}/dirrank_decl.h" "${view}/dirrank_table.h")
add_dependencies(disvm disvm_dirrank_sources)
target_sources(disvm PRIVATE dirrank/adapter.c dirrank/tree.c)
