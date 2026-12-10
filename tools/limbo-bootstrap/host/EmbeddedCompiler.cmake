# Copyright (c) 2026 bhgv
# EN: Isolate the retained compiler symbol and state space inside the DisVM binary.
# RU: Изолировать символы и состояние компилятора внутри бинарника DisVM.

add_library(limbo_embedded_objects STATIC ${limbo_embedded_sources}
  host/embedded_compile.c host/embedded_alloc.c host/embedded_stream.c)
target_include_directories(limbo_embedded_objects PRIVATE "${u}/limbo"
  "${CMAKE_CURRENT_SOURCE_DIR}/host" "${limbo_token_directory}")
target_compile_definitions(limbo_embedded_objects PRIVATE LIMBO_EMBEDDED LIMBO_FIR_LINKER
  "INCPATH=\"${u}/module\"" emit=limbo_retained_emit patch=limbo_retained_patch)
target_compile_options(limbo_embedded_objects PRIVATE -g1 -fno-omit-frame-pointer
  -fno-optimize-sibling-calls)
target_link_libraries(limbo_embedded_objects PRIVATE limbo_frontend fir_nc64 swl_nc64
  limbo_bootstrap_bio limbo_bootstrap_support limbo_bootstrap_lib9 fvm_zlib)

# Relocate the compiler before linking DisVM. Only the byte interface stays
# visible, and the libc wrappers apply solely to the compiler's own calls.
set(limbo_capsule "${CMAKE_CURRENT_BINARY_DIR}/limbo-embedded.o")
set(limbo_capsule_raw "${CMAKE_CURRENT_BINARY_DIR}/limbo-embedded-unlocalized.o")
set(limbo_wrappers)
foreach(symbol malloc calloc realloc free strdup strndup
               read pread pread64 write lseek lseek64 close atexit
               open open64 openat openat64 creat creat64 mkstemp mkstemp64
               remove unlink rename mkdir fstat fstat64 getcwd
               exits _exits exit _exit abort)
  list(APPEND limbo_wrappers "--wrap=${symbol}")
endforeach()
set(capsule_libs limbo_embedded_objects limbo_frontend fir_nc64 swl_nc64
  limbo_bootstrap_bio limbo_bootstrap_support limbo_bootstrap_lib9 fvm_zlib)
set(capsule_archives)
foreach(archive IN LISTS capsule_libs)
  list(APPEND capsule_archives "$<TARGET_FILE:${archive}>")
endforeach()
add_custom_command(OUTPUT "${limbo_capsule}" BYPRODUCTS "${limbo_capsule_raw}"
  # Allocate COMMON in the partial link so older GCC's tentative definitions
  # enter the saved state range before objcopy localizes the compiler symbols.
  # Разместить COMMON при частичной линковке, чтобы глобальные переменные
  # старых GCC вошли в сохраняемый диапазон до локализации символов.
  COMMAND "${CMAKE_LINKER}" -r -d -u limbo_embedded_compile ${limbo_wrappers}
    -T "${CMAKE_CURRENT_SOURCE_DIR}/host/embedded_sections.ld" -o "${limbo_capsule_raw}"
    --start-group ${capsule_archives} --end-group
  COMMAND "${CMAKE_OBJCOPY}" --keep-global-symbol=limbo_embedded_compile
    "${limbo_capsule_raw}" "${limbo_capsule}"
  DEPENDS ${capsule_libs} "${CMAKE_CURRENT_SOURCE_DIR}/host/embedded_sections.ld" VERBATIM)
set_source_files_properties("${limbo_capsule}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
add_library(limbo_embedded STATIC "${limbo_capsule}")
set_target_properties(limbo_embedded PROPERTIES LINKER_LANGUAGE C)
add_executable(limbo_embedded_vfs_test EXCLUDE_FROM_ALL host/test_embedded_vfs.c)
target_link_libraries(limbo_embedded_vfs_test PRIVATE limbo_embedded Threads::Threads m)
