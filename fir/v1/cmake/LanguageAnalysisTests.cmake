# Copyright (c) 2026 bhgv
# EN: Register source analysis, lowering and optimization tests.
# RU: Тесты анализа исходников, понижения и оптимизации.

# Typed scalar loop cells and immutable rune/key traversal share the source API.
if(BUILD_TESTING)
  add_test(NAME fir1_typed_loops COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/typed_loops.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# Retained cells preserve typed owners across joins and loop backedges.
if(BUILD_TESTING)
  add_test(NAME fir1_retained_loops COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/retained_loops.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# Function/block conditions share typed cells and require total return.
if(BUILD_TESTING)
  add_test(NAME fir1_function_flow COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/function_flow.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# Source initialization intersections and independent reference-cell must-flow proof.
if(BUILD_TESTING)
  add_test(NAME fir1_join_initialization COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/join_initialization.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# Block-local scalar forwarding must preserve loop, barrier and owner semantics.
if(BUILD_TESTING)
  add_test(NAME fir1_scalar_forwarding COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/scalar_forwarding.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# Overwritten scalar stores must retain observations, traps and owner publication.
if(BUILD_TESTING)
  add_test(NAME fir1_scalar_stores COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/scalar_stores.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

# One-name traversal shares typed capture, scope, debug and failure contracts.
if(BUILD_TESTING)
  add_test(NAME fir1_value_iteration COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/value_iteration.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
endif()

if(BUILD_TESTING)
  add_test(NAME fir1_as_properties COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/as_properties.py" $<TARGET_FILE:fir1> $<TARGET_FILE:fir1_opt>)
endif()

# Source aliases are annotations in the bounded executable Limbo profile.
if(BUILD_TESTING)
  add_test(NAME fir1_limbo_aliases COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/limbo_aliases.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_limbo_aliases PROPERTIES TIMEOUT 60)
endif()

# Append-only signed32 bit operations are tested through the same public CLI/library path.
if(BUILD_TESTING)
  add_executable(fir1_int_bits_api tests/int_bits_api.c)
  target_link_libraries(fir1_int_bits_api PRIVATE fir1_ir)
  add_test(NAME fir1_int_bits_api COMMAND fir1_int_bits_api)
  add_test(NAME fir1_int_bits COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/int_bits.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
  set_tests_properties(fir1_int_bits PROPERTIES TIMEOUT 120)
endif()

# Strict bool primitives and direct typed int comparisons share public CLI/C API validation.
if(BUILD_TESTING)
  add_executable(fir1_typed_predicates_api tests/typed_predicates_api.c)
  target_link_libraries(fir1_typed_predicates_api PRIVATE fir1_ir)
  add_test(NAME fir1_typed_predicates_api COMMAND fir1_typed_predicates_api)
  add_test(NAME fir1_typed_predicates COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/typed_predicates.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
  set_tests_properties(fir1_typed_predicates PROPERTIES TIMEOUT 120)
endif()

# Ordered real predicates and terminal Limbo real CFG retain strict IEEE/type contracts.
if(BUILD_TESTING)
  add_executable(fir1_real_conditions_api tests/real_conditions_api.c)
  target_link_libraries(fir1_real_conditions_api PRIVATE fir1_ir)
  add_test(NAME fir1_real_conditions_api COMMAND fir1_real_conditions_api)
  add_test(NAME fir1_real_conditions COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/real_conditions.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
  set_tests_properties(fir1_real_conditions PROPERTIES TIMEOUT 120)
endif()

# Numeric lazy decisions share CLI/library grammar and every selected backend.
if(BUILD_TESTING)
  add_executable(fir1_numeric_logic_api tests/numeric_logic_api.c)
  target_link_libraries(fir1_numeric_logic_api PRIVATE fir1_source_api fir1_ir)
  add_test(NAME fir1_numeric_logic_api COMMAND fir1_numeric_logic_api)
  add_test(NAME fir1_numeric_logic COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/numeric_logic.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
  set_tests_properties(fir1_numeric_logic PROPERTIES TIMEOUT 120)
endif()

# Exact scalar cell semantics and structured numeric Limbo paths use public libraries.
if(BUILD_TESTING)
  add_executable(fir1_numeric_cells_api tests/numeric_cells_api.c)
  target_link_libraries(fir1_numeric_cells_api PRIVATE fir1_ir)
  add_test(NAME fir1_numeric_cells_api COMMAND fir1_numeric_cells_api)
  add_test(NAME fir1_numeric_flow COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/numeric_flow.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1> ${counted_for_reference})
  set_tests_properties(fir1_numeric_flow PROPERTIES TIMEOUT 120)
endif()

# Counted numeric headers must recover through the same embedded source API.
if(BUILD_TESTING)
  add_executable(fir1_numeric_for_api tests/numeric_for_api.c)
  target_link_libraries(fir1_numeric_for_api PRIVATE fir1_source_api fir1_ir)
  add_test(NAME fir1_numeric_for_api COMMAND fir1_numeric_for_api)
endif()

# Integer identities preserve checked producer errors and existing target limits.
if(BUILD_TESTING)
  add_test(NAME fir1_integer_identities COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_identities.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_identities PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_executable(fir1_integer_identities_api tests/integer_identities_api.c)
  target_link_libraries(fir1_integer_identities_api PRIVATE fir1_source_api fir1_ir)
  add_test(NAME fir1_integer_identities_api COMMAND fir1_integer_identities_api)
endif()

# Runnable installed C99 tutorial, using exactly the public source/FIR libraries.
add_executable(fir1_integer_identities_example examples/integer-identities/main.c)
target_link_libraries(fir1_integer_identities_example PRIVATE fir1_source_api fir1_ir)

# Literal-count checks preserve FIR semantics when lowering to masked AVM1 shifts.
if(BUILD_TESTING)
  add_test(NAME fir1_swf_int_shifts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/swf_int_shifts.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_swf_int_shifts PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_executable(fir1_swf_int_shifts_api tests/swf_int_shifts_api.c)
  target_link_libraries(fir1_swf_int_shifts_api PRIVATE fir1_ir)
  add_test(NAME fir1_swf_int_shifts_api COMMAND fir1_swf_int_shifts_api)
endif()

# Known nonzero divisors preserve checked FIR semantics on the AVM1 target.
if(BUILD_TESTING)
  add_test(NAME fir1_swf_int_divmod COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/swf_int_divmod.py" $<TARGET_FILE:fir1_source>
    $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_swf_int_divmod PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_executable(fir1_swf_int_divmod_api tests/swf_int_divmod_api.c)
  target_link_libraries(fir1_swf_int_divmod_api PRIVATE fir1_ir)
  add_test(NAME fir1_swf_int_divmod_api COMMAND fir1_swf_int_divmod_api)
endif()

# Narrow only the throw effect proved absent for a discarded scalar result.
if(BUILD_TESTING)
  add_test(NAME fir1_total_arithmetic_dce COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/total_arithmetic_dce.py" $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_total_arithmetic_dce PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_test(NAME fir1_integer_pairs COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_pairs.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_pairs PROPERTIES TIMEOUT 120)
endif()

# Known bits admit bounded dynamic shifts/divisors through the shared public API.
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
  add_test(NAME fir1_integer_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_facts PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_test(NAME fir1_integer_cast_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_cast_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_cast_facts PROPERTIES TIMEOUT 120)
  add_executable(fir1_integer_cast_facts_api tests/integer_cast_facts_api.c)
  target_link_libraries(fir1_integer_cast_facts_api PRIVATE fir1_ir)
  add_test(NAME fir1_integer_cast_facts_api COMMAND fir1_integer_cast_facts_api)
  add_executable(fir1_integer_facts_api tests/integer_facts_api.c)
  target_link_libraries(fir1_integer_facts_api PRIVATE fir1_ir)
  add_test(NAME fir1_integer_facts_api COMMAND fir1_integer_facts_api)
endif()

if(BUILD_TESTING)
  add_test(NAME fir1_integer_shift_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_shift_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_shift_facts PROPERTIES TIMEOUT 120)
endif()

if(BUILD_TESTING)
  add_test(NAME fir1_integer_known_results COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_known_results.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_known_results PROPERTIES TIMEOUT 120)
endif()

# Preserve all known bits for exact modular power-of-two factors.
if(BUILD_TESTING)
  add_test(NAME fir1_integer_power_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_power_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_power_facts PROPERTIES TIMEOUT 120)
endif()

# Independent concrete-product oracle plus end-to-end sparse-factor admission.
if(BUILD_TESTING)
  add_executable(fir1_sparse_product_bits tests/integer_sparse_product_bits.c)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fir1_sparse_product_bits PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME fir1_sparse_product_bits COMMAND fir1_sparse_product_bits)
  add_test(NAME fir1_integer_sparse_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_sparse_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_sparse_facts PROPERTIES TIMEOUT 120)
endif()

# Independent signed-division oracle and actual FIR projection/admission checks.
if(BUILD_TESTING)
  add_executable(fir1_power_division_bits tests/integer_power_division_bits.c)
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fir1_power_division_bits PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  add_test(NAME fir1_power_division_bits COMMAND fir1_power_division_bits)
  add_test(NAME fir1_integer_division_facts COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/integer_division_facts.py" $<TARGET_FILE:fir1_source> $<TARGET_FILE:fir1>)
  set_tests_properties(fir1_integer_division_facts PROPERTIES TIMEOUT 120)
endif()


# Locality proof storage is pure/reentrant; private load forwarding preserves leases.
if(BUILD_TESTING)
 add_executable(fir1_locality_api tests/locality_api.c)
 target_link_libraries(fir1_locality_api PRIVATE fir1_ir)
 if(UNIX)
  find_package(Threads REQUIRED)
  target_compile_definitions(fir1_locality_api PRIVATE FIR_LOCALITY_THREADS=1)
  target_link_libraries(fir1_locality_api PRIVATE Threads::Threads)
 endif()
 add_test(NAME fir1_locality_api COMMAND fir1_locality_api)
 if(TARGET fir1_table_run)
  add_test(NAME fir1_private_tables COMMAND "${Python3_EXECUTABLE}"
   "${CMAKE_CURRENT_SOURCE_DIR}/tests/private_tables.py" "$<TARGET_FILE:fir1>" "$<TARGET_FILE:fir1_table_run>")
 endif()
endif()


# Changed passes link before the archive; only explicit wrong semantics count.
if(BUILD_TESTING AND TARGET fir1_table_run)
 add_test(NAME fir1_locality_controls COMMAND "${Python3_EXECUTABLE}"
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/locality_controls.py" "$<TARGET_FILE:fir1_ir>"
  "$<TARGET_FILE:fir1_io>" "$<TARGET_FILE:fir1_table_run>" "${CMAKE_C_COMPILER}")
 set_tests_properties(fir1_locality_controls PROPERTIES TIMEOUT 180)
endif()
