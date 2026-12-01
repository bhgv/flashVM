# Copyright (c) 2026 bhgv
# EN: Register numeric, string and table execution tests and C API clients.
# RU: Тесты выполнения чисел, строк и таблиц и клиенты API C.

# Big terminal decisions use the authoritative source grammar and direct scalar Dis backend.
if(BUILD_TESTING)
  add_test(NAME fir1_big_decisions COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/big_decisions.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
endif()

# Typed long shifts retain int count semantics even in the independent compiler build.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_big_shifts COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/big_shifts.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_big_shifts COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/big_shifts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1> -)
  endif()
endif()

# New table operations are exercised through the authoritative Coco/R source and FIR APIs.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_table_mutation COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_mutation.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_table_mutation COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_mutation.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Terminal-arm lexical scopes must isolate incoming SSA environments and live owners.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_table_arms COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_arms.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_table_arms COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_arms.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Comparisons are normalized values, not merely terminal branch syntax.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_table_comparisons COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_comparisons.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_table_comparisons COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_comparisons.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Lazy operands must never execute in the skipped CFG arm; cells have no owner ABI.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_short_circuit COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/short_circuit.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_short_circuit COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/short_circuit.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Compound update captures must survive effects and optimization without reevaluation.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_compound_tables COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/compound_tables.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_compound_tables COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/compound_tables.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# String primitives must count Unicode scalars and preserve aliases/checked bounds.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_unicode_strings COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/unicode_strings.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_unicode_strings COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/unicode_strings.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Public IR constructors must preserve the same UTF-8 invariant as textual parsing.
if(BUILD_TESTING)
  add_executable(fir1_string_api tests/string_api.c)
  target_link_libraries(fir1_string_api PRIVATE fir1_ir)
  add_test(NAME fir1_string_api COMMAND fir1_string_api)
endif()

# Int arithmetic must normalize every result before reuse as Unicode indexes or casts.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_int_arithmetic COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/int_arithmetic.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_int_arithmetic COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/int_arithmetic.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# String allocations and typed bit operations must agree across reference and Dis execution.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_text_bits COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_bits.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_text_bits COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_bits.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# In-process callers must obey the same string types/effects as textual FIR clients.
if(BUILD_TESTING)
  add_executable(fir1_text_api tests/text_api.c)
  target_link_libraries(fir1_text_api PRIVATE fir1_ir)
  add_test(NAME fir1_text_api COMMAND fir1_text_api)
endif()

# Checked int shifts must agree across reference and Dis execution.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_int_shifts COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/int_shifts.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_int_shifts COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/int_shifts.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# In-process callers must obey the same int shift types/effects as textual FIR clients.
if(BUILD_TESTING)
  add_executable(fir1_int_shift_api tests/int_shift_api.c)
  target_link_libraries(fir1_int_shift_api PRIVATE fir1_ir)
  add_test(NAME fir1_int_shift_api COMMAND fir1_int_shift_api)
endif()

# String ordering and checked int conversion must agree across reference and Dis execution.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_text_values COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_values.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_text_values COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_values.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# In-process callers must obey the same string types/effects as textual FIR clients.
if(BUILD_TESTING)
  add_executable(fir1_text_order_api tests/text_order_api.c)
  target_link_libraries(fir1_text_order_api PRIVATE fir1_ir)
  add_test(NAME fir1_text_order_api COMMAND fir1_text_order_api)
endif()

# Hybrid constructors and ordered field effects must agree across reference and Dis execution.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_table_literals COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_literals.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_table_literals COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_literals.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Reused IDE-style C99 services must retire scanner/debug roots after failed constructors.
if(BUILD_TESTING)
  add_executable(fir1_table_literal_api tests/table_literal_api.c)
  target_link_libraries(fir1_table_literal_api PRIVATE fir1_source_api fir1_ir)
  add_test(NAME fir1_table_literal_api COMMAND fir1_table_literal_api)
endif()

# Relative sequence positions must agree across reference and Dis execution.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_relative_sequences COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/relative_sequences.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_relative_sequences COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/relative_sequences.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Resized writes preserve typed range provenance and observable mutation effects.
if(BUILD_TESTING)
  add_executable(fir1_splice_api tests/splice_api.c)
  target_link_libraries(fir1_splice_api PRIVATE fir1_ir)
  add_test(NAME fir1_splice_api COMMAND fir1_splice_api)
  if(FIR_TABLE_CORE_ROOT)
    add_test(NAME fir1_table_splice COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_splice.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_table_run>)
  else()
    add_test(NAME fir1_table_splice COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_splice.py" $<TARGET_FILE:fir1_source>
      $<TARGET_FILE:fir1> -)
  endif()
endif()

# Retained table ownership is observable even if no SSA result is consumed.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    set(lease_reference $<TARGET_FILE:fir1_table_run>)
  else()
    set(lease_reference -)
  endif()
  add_test(NAME fir1_table_leases COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/table_leases.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${lease_reference})
endif()

# Ownership must agree at joins/backedges before any backend publishes output.
if(BUILD_TESTING)
  add_test(NAME fir1_lease_flow COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/lease_flow.py" $<TARGET_FILE:fir1>)
endif()

# IDE/library callers can construct IR without using the textual parser.
if(BUILD_TESTING)
  add_executable(fir1_lease_flow_api tests/lease_flow_api.c)
  target_link_libraries(fir1_lease_flow_api PRIVATE fir1_ir)
  add_test(NAME fir1_lease_flow_api COMMAND fir1_lease_flow_api)
endif()

# Executable loops use function-local big cells and bounded reference ownership.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    set(loop_reference $<TARGET_FILE:fir1_table_run>)
  else()
    set(loop_reference -)
  endif()
  add_test(NAME fir1_source_loops COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/loops.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${loop_reference})
endif()

if(BUILD_TESTING)
  add_executable(fir1_loops_api tests/loops_api.c)
  target_link_libraries(fir1_loops_api PRIVATE fir1_source_api fir1_ir)
  add_test(NAME fir1_loops_api COMMAND fir1_loops_api)
endif()

# Structured loop branches preserve mutable locals and cursor transfer semantics.
if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    set(control_reference $<TARGET_FILE:fir1_table_run>)
  else()
    set(control_reference -)
  endif()
  add_test(NAME fir1_loop_control COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/loop_control.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${control_reference})
endif()

if(BUILD_TESTING)
  if(FIR_TABLE_CORE_ROOT)
    set(counted_for_reference $<TARGET_FILE:fir1_table_run>)
  else()
    set(counted_for_reference -)
  endif()
  add_test(NAME fir1_counted_for COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/counted_for.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()
