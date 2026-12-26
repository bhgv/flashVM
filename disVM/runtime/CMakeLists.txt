# Copyright (c) 2026 bhgv
# EN: Native Dis configuration; compose ordered build and test modules.
# RU: Конфигурация нативного Dis; последовательное подключение сборки и тестов.
cmake_minimum_required(VERSION 3.10)
project(disvm_runtime VERSION 0.173.0 LANGUAGES C)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/RuntimePlatform.cmake")
dvm_runtime_select_backend("${CMAKE_SYSTEM_NAME}" "${CMAKE_SYSTEM_PROCESSOR}"
  "${CMAKE_SIZEOF_VOID_P}" runtime_backend)
include(CheckCSourceCompiles)
if(runtime_backend STREQUAL "arm64")
  check_c_source_compiles("#if !defined(__aarch64__)
#error Selected ARM64 backend requires an AArch64 C compiler
#endif
int main(void) { return 0; }" DVM_RUNTIME_COMPILER_ARM64)
  if(NOT DVM_RUNTIME_COMPILER_ARM64)
    message(FATAL_ERROR "ARM64 runtime selected but the C compiler does not target AArch64")
  endif()
elseif(runtime_backend STREQUAL "riscv64")
  check_c_source_compiles("#if !defined(__riscv) || __riscv_xlen != 64
#error Selected RV64 backend requires an RV64 C compiler
#endif
int main(void) { return 0; }" DVM_RUNTIME_COMPILER_RV64)
  if(NOT DVM_RUNTIME_COMPILER_RV64)
    message(FATAL_ERROR "RV64 runtime selected but the C compiler does not target RV64")
  endif()
else()
  check_c_source_compiles("#if !defined(__x86_64__)
#error Selected AMD64 backend requires an x86-64 C compiler
#endif
int main(void) { return 0; }" DVM_RUNTIME_COMPILER_AMD64)
  if(NOT DVM_RUNTIME_COMPILER_AMD64)
    message(FATAL_ERROR "AMD64 runtime selected but the C compiler does not target x86-64")
  endif()
endif()

message(STATUS "DisVM Linux64 runtime backend: ${runtime_backend}")
option(DVM_RUNTIME_NATIVE_DEMO "Build the documented native module tutorial" OFF)
option(DVM_RUNTIME_COMPILER "Link our C99 compiler/linker library service" OFF)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS ON)
find_package(PythonInterp 3 REQUIRED)
find_package(Threads REQUIRED)
get_filename_component(root "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(DVM_FLASHVM_SOURCE_ROOT "${root}/flashVM" CACHE PATH "Shared FlashVM source")
include("${root}/external/Dependencies.cmake")
fvm_add_zlib()
fvm_add_sqlite()
fvm_add_external(libarchive archive_static)
fvm_add_external(libgit2 libgit2package)
set(LIMBO_BOOTSTRAP_CELL_BYTES 8 CACHE STRING "Native-cell experimental compiler" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Build focused runtime checks separately" FORCE)
set(LIMBO_RETAINED_COMPILER ON)
set(LIMBO_EMBEDDED_COMPILER ON)
set(LIMBO_FIR_NC64_ROOT "${root}/fir/v1/nc64")
set(LIMBO_NC64_LINKER_ROOT "${root}/linker/nc64")
add_subdirectory("${root}/tools/limbo-bootstrap" bootstrap EXCLUDE_FROM_ALL)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LimboToolchain.cmake")
add_subdirectory("${root}/compiler/limbo/symbols" limbo-symbols EXCLUDE_FROM_ALL)
add_subdirectory("${root}/disVM/host" host)
add_subdirectory("${root}/common/owned" owned)
set(u "${root}/disVM/upstream")
set(view "${CMAKE_CURRENT_BINARY_DIR}/native")
file(MAKE_DIRECTORY "${view}")
# Keep setjmp in the original caller while attaching owner-local cleanup marks.
execute_process(COMMAND "${PYTHON_EXECUTABLE}" "${root}/disVM/host/prepare_native_errors.py"
 --source "${u}/emu/port/dat.h" --output "${view}/dat.h" RESULT_VARIABLE error_prepared)
if(NOT error_prepared EQUAL 0)
 message(FATAL_ERROR "Native error checkpoint preparation failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
 "${u}/emu/port/dat.h" "${root}/disVM/host/prepare_native_errors.py")

file(READ "${u}/include/isa.h" isa)
string(REPLACE "IBY2WD\t= 4" "IBY2WD\t= 8" isa "${isa}")
string(REPLACE "XMAGIC\t= 819248" "XMAGIC\t= 819264" isa "${isa}")
string(REPLACE "SMAGIC\t= 923426" "SMAGIC\t= 923442" isa "${isa}")
file(GENERATE OUTPUT "${view}/isa.h" CONTENT "${isa}")
file(READ "${u}/include/interp.h" native_interp)
# EN/RU: A hook belongs to its OS-thread owner; collectors never inherit it.
# Callback принадлежит владельцу OS-потока; сборщики его не наследуют.
set(monitor_declaration "extern\tvoid\t\t(*heapmonitor)(int, void*, ulong);")
string(FIND "${native_interp}" "${monitor_declaration}" monitor_position)
if(monitor_position LESS 0)
    message(FATAL_ERROR "Heap monitor header declaration changed")
endif()
string(REPLACE "${monitor_declaration}" "extern __thread void (*heapmonitor)(int, void *, ulong);" native_interp "${native_interp}")
string(REPLACE "\tint\tnsend;" "\tWORD\tnsend;" native_interp "${native_interp}")
string(REPLACE "\tint\tnrecv;" "\tWORD\tnrecv;" native_interp "${native_interp}")
string(REPLACE "\tuchar *code; // Generated instructions" "\tunsigned long generation; /* Host loaded-code identity, never reused. */\n\tuchar *code; // Generated instructions" native_interp "${native_interp}")
string(REPLACE "\tint\tmptype;" "\tstruct DVM_ScalarFiles *scalar_files; /* Native Styx route grant. */\n\tint\tmptype;" native_interp "${native_interp}")
string(REPLACE "\tint\tmptype;" "\tstruct DVM_ExportShapes *export_shapes; /* Owned immutable compiler metadata. */\n\tint\tmptype;" native_interp "${native_interp}")
string(REPLACE "\tint\tmptype;" "\tstruct SblMap *script_symbols; /* Owned symbols of an interpreted Limbo script. */\n\tstruct SblMap *debug_symbols; /* Atomically published debugger companion symbols. */\n\tint\tmptype;" native_interp "${native_interp}")
string(REPLACE "\tint\tmptype;" "\tuchar *migration_image; /* Optional exact successfully parsed upload source. */\n\tsize_t migration_size; /* Extent of the immutable image. */\n\tint\tmptype;" native_interp "${native_interp}")
# Route hosted C write barriers through the same scalar fields as the collector.
string(REPLACE "\tuvlong native64epoch;" "\tint migration_first; /* Fresh continuation dispatches its first opcode in C. */\n\tuvlong native64epoch;" native_interp "${native_interp}")
string(REPLACE "\tuvlong native64epoch;" "\tint debug_local; /* Scoped in-process debugger uses individual opcodes. */\n\tuvlong native64epoch;" native_interp "${native_interp}")
string(APPEND native_interp "\n#ifdef DVM_RUNTIME_GC_FIELDS\n#include \"gc_fields.h\"\n#undef Setmark\n#define Setmark(h) dvm_runtime_gc_mark(&(h)->color, &mutator, &nprop)\n#endif\n")
file(GENERATE OUTPUT "${view}/interp.h" CONTENT "${native_interp}\n#include \"disvm/native_context.h\"\nextern REG *dvm_native_registers(void);\n#define DVM_R (*dvm_native_registers())\nextern int dvm_runtime_leaf(Jit *, int, REG *);\nextern int dvm_runtime_fast(int, int (*)(REG *), REG *);\nextern unsigned long dvm_runtime_instructions;\nextern unsigned long dvm_runtime_instruction_limit;\nextern void dvm_runtime_step(void);\n")
set(host_prepare_args)
set(channel_prepare_inputs
  prepare_channel_constructors.py prepare_channel_matches.py
  prepare_alt_results.py prepare_alt_waits.py prepare_remote_alt.py prepare_channel_queues.py
  prepare_channel_buffer.py)
set(host_prepare_products "${view}/limboscriptmod.h" "${view}/proxyhost_decl.h" "${view}/proxyhost_table.h"
  "${view}/proxygc_decl.h" "${view}/proxygc_table.h")
if(DVM_RUNTIME_COMPILER)
  add_subdirectory("${root}/disVM/compiler" compiler)
  list(APPEND host_prepare_args --fircompiler "${root}/disVM/module/fircompiler.m")
  list(APPEND host_prepare_products "${view}/fircompilermod.h")
endif()
list(APPEND host_prepare_args --unibus "${root}/disVM/module/unibus.m")
list(APPEND host_prepare_products "${view}/unibusmod.h")
if(DVM_RUNTIME_NATIVE_DEMO)
  set(native_demo_root "${root}/disVM/examples/native-module")
  set(DVM_LIMBO_BINDINGS "" CACHE FILEPATH "Our Coco/R Limbo C-interface generator")
  if(NOT EXISTS "${DVM_LIMBO_BINDINGS}")
    message(FATAL_ERROR "Native tutorial requires DVM_LIMBO_BINDINGS")
  endif()
  list(APPEND host_prepare_args --native-demo "${native_demo_root}/nativedemo.m" --native-bindings "${DVM_LIMBO_BINDINGS}")
  list(APPEND host_prepare_products "${view}/nativedemo_native.h")
endif()
file(GLOB register_inputs "${u}/libinterp/*.c" "${u}/libinterp/*.h")
list(APPEND register_inputs "${u}/include/vmfetch.h" "${u}/include/vmchannel.h")
set(runtime_inputs ${register_inputs} "${u}/include/isa.h" "${u}/include/interp.h")
set(runtime_view_products
  "${view}/exception.c" "${view}/runt.h" "${view}/sysmod.h" "${view}/unsupported.c"
  "${view}/srv.c" "${view}/srvmod.h" "${view}/loadermod.h" "${view}/mathmod.h"
  "${view}/bigtablemod.h" "${view}/processctlmod.h" ${host_prepare_products})
foreach(register_input IN LISTS register_inputs)
  get_filename_component(register_name "${register_input}" NAME)
  list(APPEND runtime_view_products "${view}/${register_name}")
endforeach()
list(REMOVE_DUPLICATES runtime_view_products)
# Preserve the completed view on configure, including its later host adaptations.
# Give Make a file dependency when the preparation command's options change.
file(GENERATE OUTPUT "${view}/prepare-options.txt" CONTENT "${host_prepare_args}\n")
if(EXISTS "${view}/prepare.stamp")
  foreach(product IN LISTS runtime_view_products)
    if(NOT EXISTS "${product}")
      file(REMOVE "${view}/prepare.stamp")
      break()
    endif()
  endforeach()
endif()
# One owning target prepares this mutable source view. Consumers must never
# independently execute the same rewriting command in parallel Make subgraphs.
add_custom_command(OUTPUT "${view}/prepare.stamp"
 BYPRODUCTS ${runtime_view_products}
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare.py"
   --compiler "$<TARGET_FILE:limbo_dis>" --sys "${u}/module/sys.m" ${host_prepare_args} --source "${u}/libinterp" --output "${view}"
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_guarded_leaves.py" --output "${view}"
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_owner_monitor.py" --output "${view}"
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_namespace.py" --output "${view}"
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_proxyhost.py"
   --compiler "$<TARGET_FILE:limbo_dis>" --interface "${root}/disVM/module/proxyhost.m" --output "${view}"
 COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_proxyhost.py"
   --module Proxygc --compiler "$<TARGET_FILE:limbo_dis>" --interface "${root}/disVM/module/proxygc.m" --output "${view}"
 COMMAND "${CMAKE_COMMAND}" -E touch "${view}/prepare.stamp"
    DEPENDS "${view}/prepare-options.txt" "${root}/disVM/host/prepare_native_registers.py"
    prepare_owner_monitor.py prepare_namespace.py prepare_guarded_leaves.py prepare_proxyhost.py
    "${root}/disVM/module/proxyhost.m" "${root}/disVM/module/proxygc.m" ${channel_prepare_inputs} limbo_dis
    prepare.py prepare_jit_publication.py jit_publication.h prepare_string_view.py
    string_view_sync.h prepare_channel_new.py prepare_record_new.py record_new.h
    prepare_mapped_cons.py mapped_cons.h prepare_raw_cons.py raw_cons.h
    prepare_scalar_cons.py scalar_cons.h "${root}/disVM/examples/native-module/nativedemo.m" ${DVM_LIMBO_BINDINGS}
    "${root}/disVM/module/bigtable.m" "${root}/disVM/module/processctl.m" ${runtime_inputs} "${root}/disVM/module/unibus.m"
    "${root}/disVM/module/fircompiler.m" "${root}/disVM/module/limboscript.m" native_tables.c relative_sequence.c prepare_exception.py
    prepare_migration.py prepare_type_counts.py prepare_heap_counts.py prepare_opcode_counts.py prepare_module_counts.py
    prepare_debug_dispatch.py prepare_instruction_profile.py
    prepare_snapshots.py prepare_observations.py prepare_jit_counts.py prepare_pointer_builder.py
    prepare_pointer_tail.py prepare_owner_tail.py prepare_aggregate_tail.py prepare_shared_pointer.py
    prepare_shared_bytes.py prepare_shared_mapped.py shared_mapped.h prepare_shared_head.py
    shared_head.h prepare_shared_list_pointer.py shared_list_pointer.h prepare_shared_list_bytes.py
    shared_list_bytes.h prepare_shared_integer.py shared_integer.h prepare_shared_arithmetic.py
    shared_arithmetic.h prepare_shared_shift.py shared_shift.h prepare_shared_branch.py
    shared_branch.h prepare_shared_array_length.py shared_array_length.h prepare_shared_real_conversion.py
    shared_real_conversion.h prepare_shared_real_arithmetic.py shared_real_arithmetic.h prepare_shared_real_branch.py
    shared_real_branch.h prepare_shared_string_branch.py shared_string_branch.h prepare_shared_string_length.py
    shared_string_length.h prepare_shared_list_length.py shared_list_length.h prepare_bytes_tail.py
    shared_bytes.h bytes_fast.h shared_pointer.h aggregate_fast.h
    owner_fast.h prepare_roots.py prepare_boundary_counts.py prepare_stack_check.py
    prepare_gc_fields.py "${u}/include/interp.h" root_registry.h pointer_builder.h
    heap_snapshot.h module_counts.h heap_counts.h type_counts.h
    exception_host.h table_leases.h "${u}/emu/port/exception.c" "${root}/common/table/relative.h"
    "${u}/module/sys.m" "${u}/module/srv.m" "${u}/module/loader.m" "${u}/module/math.m"
    "${u}/emu/port/srv.c" VERBATIM)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${runtime_inputs}
  "${root}/disVM/host/prepare_native_registers.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/prepare_guarded_leaves.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/prepare_owner_monitor.py")
set(core alt conv dec disc exception gc heap link load loader math raise readmod runt stack string validstk xec comp-${runtime_backend})
set(sources)
foreach(unit IN LISTS core)
 list(APPEND sources "${view}/${unit}.c")
endforeach()
add_custom_target(disvm_runtime_sources DEPENDS "${view}/prepare.stamp")
set_property(SOURCE "${view}/gc.c" APPEND PROPERTY COMPILE_DEFINITIONS rungc=dvm_retained_rungc)
add_executable(disvm
    "${root}/common/debug/ide_native_report.c"
    diagnostics/instruction_profile.c diagnostics/function_profile.c
    "${DVM_FLASHVM_SOURCE_ROOT}/src/capi/function_profile_store.c"
    "${DVM_FLASHVM_SOURCE_ROOT}/ports/styxrpc_stats_port.c"
    "${root}/disVM/host/refcount.c"
    "${root}/disVM/host/object_guard.c"
    "${root}/disVM/host/guard_registry.c"
    "${root}/disVM/host/cell_access.c"
    "${root}/disVM/host/range_access.c"
    "${root}/disVM/host/small_range.c"
    "${root}/disVM/host/owner_scope.c"
    "${root}/disVM/host/owner_slot.c"
    main.c
    native_jump.c
    runqueue.c
    runqueue_native.c
    process_lifetime.c
    owner_messages.c
    diagnostics/mailbox.c
    diagnostics/location.c
    diagnostics/stack.c
    channel_match.c
    host_cancellations.c
    thread_registrar.c
    queue_probe.c
    managed_workers.c
    process_environment.c
    child_wait.c
    vfs/path.c
    vfs/group.c
    vfs/mutations.c
    vfs/sys.c
    vfs/boot.c vfs/walk_boot.c
    vfs/launch/service.c vfs/launch/service_wait.c vfs/launch/address.c vfs/launch/address_guard.c vfs/launch/route.c
    vfs/launch/movie_offer.c
    vfs/launch/terminal.c
    vfs/launch/admission.c
    vfs/launch/ticket.c vfs/launch/contract.c vfs/launch/contract_request.c module_interface/contract.c module_interface/launch.c module_interface/binding.c module_interface/environment.c
    vfs/launch/accept.c
    vfs/launch/prepare.c
    vfs/loader.c
    vfs/module_file.c
    vfs/remove.c
    vfs/wstat.c
    vfs/observation.c
    vfs/anchor.c
    vfs/resource.c
    vfs/resolution.c
    vfs/resource_groups.c
    vfs/cwd_acquire.c
    vfs/resource_wait.c
    file_gate.c
    vfs/changes_ack.c
    vfs/sysevents.c
    vfs/sysevents_watch.c
    vfs/sysevents_stream.c
    vfs/sysevents_device.c
    vfs/eventfs.c
    vfs/eventfile.c
    vfs/notice.c
    vfs/changes.c
    vfs/changes_refresh.c
    vfs/cancel.c
    vfs/provider.c vfs/provider_capture.c vfs/provider_walk.c vfs/provider_launch.c
    vfs/volume/common.c vfs/volume/tree_index.c vfs/volume/tree_handles.c
    vfs/volume/archive.c vfs/volume/git.c vfs/volume/sqlite_volume.c
    vfs/volume/sqlite_tree.c vfs/volume/sqlite_stream.c vfs/volume/sqlar.c vfs/volume/options.c
    vfs/volume/sqlite_anchor.c vfs/volume/sqlite_image.c vfs/volume/shell_mount.c
    "${DVM_FLASHVM_SOURCE_ROOT}/ports/linux/anchor_fd.c"
    vfs/layer_bind.c
    vfs/managed_publish.c
    vfs/managed_array.c
    vfs/managed_list.c
    vfs/managed_call.c
    vfs/managed_ref.c
    vfs/live_fields.c vfs/live_ref_proxy.c vfs/live_ref_dispatch.c
    vfs/managed_gateway.c
    vfs/auto_access.c
    vfs/union_io.c vfs/directory.c vfs/directory_names.c
    vfs/io_result.c
    vfs/handle.c
    vfs/byte_pipe.c
    file_slots.c
    launch_files.c
    descriptor_view.c
    pipe_sys.c
    launch_fd_view.c
    seek_sys.c
    metadata_wait.c
    open_wait.c
    close_worker.c
    runtime_gc.c
    runtime_rc.c
    gc/common/module_graph.c
    gc/common/graph_storage.c
    gc/common/concurrent_trace_guard.c
    gc/common/concurrent_runtime.c
    gc/common/collector_environment.c
    gc/common/native_admission.c
    gc/fast/retirement_pass.c
    gc/fast/exception_retirement.c
    gc/fast/managed_retirement.c
    gc/common/process_roots.c
    gc/fast/graph_confirmation.c
    gc/fast/packet_budget.c
    gc/fast/file_retirement.c
    gc/fast/table_retirement.c
    gc/fast/module_retirement.c
    gc/common/graph_capture.c
    gc/cycles/cycle_pass.c
    gc/duke/snapshot_growth.c
    gc/duke/large_graph_pass.c
    retirement_queue.c
    gc_fields.c
    type_counts.c
    type_counts_probe.c
    heap_counts.c
    heap_counts_probe.c
    opcode_counts_probe.c
    module_counts.c
    module_registry.c
    module_counts_probe.c
    heap_snapshot.c
    migration/trace.c
    migration/state_wire.c
    migration/state_source.c
    migration/source_frames.c
    migration/source_graph.c
    migration/source_regions.c
    migration/module_bindings.c
    migration/descriptors.c
    migration/grants.c
    migration/channel_values.c
    migration/channel_grants.c
    migration/permit.c
    migration/ids.c
    migration/state_read.c
    migration/restore_stack.c
    migration/activation.c
    migration/state_restore.c
    migration/state_regions.c
    heap_pool.c
    root_registry.c
    root_batch.c
    root_registry_probe.c
    pointer_stage.c
    record_new.c
    allocation_publication.c
    record_storage.c
    mapped_cons.c
    mapped_prepare.c
    raw_cons.c
    scalar_cons.c
    scalar_tail.c
    value_prepare.c
    pointer_transaction.c
    pointer_prepare.c
    pointer_builder.c
    owner_fast.c
    shared_pointer.c
    shared_access.c
    shared_bytes.c
    shared_mapped.c
    string_view_sync.c
    jit_publication.c
    jit_quarantine.c
    jit_fault/context.c
    jit_fault/fp_context.c
    jit_fault/fp_view.c
    jit_fault/fpsimd_records.c
    jit_fault/handler.c
    jit_fault/owner.c
    jit_fault/invoke.c
    heap_commit.c
    heap_hold.c
    list_hold.c
    shared_head.c
    shared_list_pointer.c
    shared_list_bytes.c
    shared_integer.c
    integer_value.c
    arithmetic_value.c
    shared_arithmetic.c
    exception_reserve.c
    shared_shift.c
    shift_value.c
    shared_branch.c
    branch_value.c
    shared_array_length.c
    array_length_value.c
    shared_real_conversion.c
    real_conversion_value.c
    shared_real_arithmetic.c
    real_arithmetic_value.c
    shared_real_branch.c
    real_branch_value.c
    shared_string_branch.c
    string_branch_value.c
    shared_string_length.c
    string_length_value.c
    shared_list_length.c
    list_length_value.c
    byte_transfer.c
    bytes_fast.c
    aggregate_fast.c
    pointer_builder_probe.c
    heap_snapshot_probe.c
    service_counts_probe.c
    managed_owner.c
    managed_owner_service.c
    managed_access.c
    managed_owner_probe.c
    guard_registry_probe.c
    sleep_sys.c
    read_sys.c
    write_sys.c
    formatted_sys.c
    io_buffer.c
    clock_sys.c
    sys_capture.c
    sys_scalar_result.c
    remote_managed.c
    proxyhost.c
    proxy_gc.c
    proxy_gc_queue.c
    proxyhost_call.c
    remote_managed_probe.c
    filesystem_sys.c
    srv_adapter.c
    bigtable.c
    processctl.c
    "${u}/libmath/blas.c"
    "${u}/libmath/gemm.c"
    "${u}/libmath/pow10.c"
    "${view}/srv.c"
    "${view}/unsupported.c"
    ${sources}
    "${root}/disVM/host/native_registers.c"
)
add_dependencies(disvm disvm_runtime_sources)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_options(disvm PRIVATE -g1 -fno-omit-frame-pointer -fno-optimize-sibling-calls)
endif()
target_sources(disvm PRIVATE compiler_limbo.c compiler_limbo_input.c script_load.c script_events.c script_fault.c
    script_output.c script_symbols.c)
target_link_libraries(disvm PRIVATE limbo_sblmap limbo_embedded)
if(DVM_RUNTIME_COMPILER)
  set(image_codecs "${DVM_FLASHVM_SOURCE_ROOT}/src/capi")
  add_subdirectory("${DVM_FLASHVM_SOURCE_ROOT}/external/libpng" image-png EXCLUDE_FROM_ALL)
  add_subdirectory("${DVM_FLASHVM_SOURCE_ROOT}/external/libjpeg" image-jpeg EXCLUDE_FROM_ALL)
  add_library(disvm_scene_images STATIC compiler_image.c
    "${image_codecs}/swf_png_c.c" "${image_codecs}/swf_jpeg_c.c"
    "${image_codecs}/swf_image_c.c" "${image_codecs}/gif_lzw_stream.c")
  target_include_directories(disvm_scene_images PRIVATE "${image_codecs}" "${DVM_FLASHVM_SOURCE_ROOT}/include")
  target_compile_definitions(disvm_scene_images PRIVATE FVM_HAS_IMAGE_CODECS=1)
  target_link_libraries(disvm_scene_images PRIVATE disvm_compiler_engine fvm_png fvm_jpeg)
  target_sources(disvm PRIVATE compiler_native.c compiler_avm1_include.c)
  target_compile_definitions(disvm PRIVATE DVM_RUNTIME_COMPILER=1)
  target_link_libraries(disvm PRIVATE disvm_compiler_engine disvm_scene_images)
endif()

if(DVM_RUNTIME_NATIVE_DEMO)
  target_sources(disvm PRIVATE "${native_demo_root}/native.c")
  target_compile_definitions(disvm PRIVATE DVM_RUNTIME_NATIVE_DEMO=1)
endif()
target_compile_definitions(disvm PRIVATE DVM_RUNTIME_INSTRUCTION_PROFILE=1 DVM_NATIVE_REGISTERS=1 DVM_RUNTIME_GC_FIELDS=1 DVM_RUNTIME_VERSION="${PROJECT_VERSION}" DVM_RUNTIME_BACKEND="${runtime_backend}")
target_compile_options(disvm PRIVATE -fno-strict-aliasing)
target_include_directories(disvm PRIVATE "${DVM_FLASHVM_SOURCE_ROOT}/src/core" "${DVM_FLASHVM_SOURCE_ROOT}/ports")
target_include_directories(disvm PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${root}/common/table" "${view}" "${root}/disVM/host/include" "${u}/Linux/arm/include"
 "${u}/include" "${u}/emu/port" "${root}/disVM/include")
target_link_libraries(disvm PRIVATE fvm_owned_table disvm_flashvm_host limbo_bootstrap_lib9 limbo_bootstrap_support limbo_bootstrap_lib9 m)



execute_process(COMMAND "${PYTHON_EXECUTABLE}" "${root}/disVM/libraries/prepare.py"
  --source "${u}" --output "${view}/libraries" --cells 8 RESULT_VARIABLE library_prepared)
if(NOT library_prepared EQUAL 0)
  message(FATAL_ERROR "Native library source preparation failed")
endif()
file(GLOB library_sources "${u}/appl/lib/*.b")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${library_sources}
  "${root}/disVM/libraries/prepare.py")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ModuleProducts.cmake")
option(DVM_RUNTIME_TESTS "Run real native Dis IDE service regressions" ON)
if(DVM_RUNTIME_TESTS)
  # The reference executable is a test oracle. Production recipes use limbo_dis.
  add_custom_target(disvm_reference_compiler ALL DEPENDS limbo-bootstrap limbo_embedded_vfs_test)
  add_test(NAME disvm_compiler_virtual_inputs COMMAND "$<TARGET_FILE:limbo_embedded_vfs_test>")
  set_tests_properties(disvm_compiler_virtual_inputs PROPERTIES TIMEOUT 20)
endif()
set(DVM_REMOTE_TESTS ${DVM_RUNTIME_TESTS} CACHE BOOL "Native proxy lifecycle checks" FORCE)
add_subdirectory("${root}/disVM/remote" remote)
target_link_libraries(disvm PRIVATE disvm_remote_session)

# EN/RU: Production host targets stay active; historical reference registrations
# are archived. Native-only acceptance is the sole default test profile.
# Host-цели остаются; исторические reference-регистрации больше не подключаются.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DebuggerSources.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/RuntimeProducts.cmake")
target_link_libraries(disvm PRIVATE fvm_sqlite archive_static libgit2package ZLIB::ZLIB ${CMAKE_DL_LIBS})
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/NativeOnlyTests.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/NativeUnitTests.cmake")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ExportTests.cmake")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/TerminalLaunch.cmake")
