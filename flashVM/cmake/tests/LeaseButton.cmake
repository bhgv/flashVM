# Copyright (c) 2026 bhgv
# EN: Build the AS3 button tutorial from source and exercise the real DSO.
# RU: Собирать учебную кнопку AS3 из исходника и проверить настоящую DSO.

if(FVM_TEST_NATIVE_AS3 AND UNIX AND NOT ANDROID AND TARGET flashvm_tests_styxrpc_host)
    fvm_native_as3_host(button_compiler button_compiler_target)
    set(button_source "${PROJECT_SOURCE_DIR}/examples/embedding/lease_button")
    set(button_movie "${PROJECT_BINARY_DIR}/LeaseButtonMovie.swf")
    add_custom_command(OUTPUT "${button_movie}"
        COMMAND "${button_compiler}" "${button_movie}" "${button_source}/LeaseButtonMovie.as"
        DEPENDS "${button_source}/LeaseButtonMovie.as" ${button_compiler_target} "${button_compiler}"
        VERBATIM)
    add_custom_target(fvm_lease_button_movie DEPENDS "${button_movie}")
    add_library(fvm_lease_button_module MODULE "${button_source}/module.c")
    target_include_directories(fvm_lease_button_module PRIVATE "${PROJECT_SOURCE_DIR}/include")
    set_target_properties(fvm_lease_button_module PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF C_VISIBILITY_PRESET hidden)
    add_executable(flashvm_lease_button_demo "${button_source}/main.c" "${button_source}/lesson.c")
    target_link_libraries(flashvm_lease_button_demo PRIVATE flashvm_styxrpc)
    set_target_properties(flashvm_lease_button_demo PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    add_dependencies(flashvm_lease_button_demo fvm_lease_button_movie fvm_lease_button_module)
    add_test(NAME flashvm_lease_button_demo COMMAND flashvm_lease_button_demo
        "${button_movie}" "$<TARGET_FILE:fvm_lease_button_module>")
    set_tests_properties(flashvm_lease_button_demo PROPERTIES TIMEOUT 60)
    target_sources(flashvm_tests_styxrpc_host PRIVATE "${button_source}/lesson.c")
    target_compile_definitions(flashvm_tests_styxrpc_host PRIVATE
        FVM_LEASE_BUTTON_MOVIE="${button_movie}" FVM_LEASE_BUTTON_MODULE="$<TARGET_FILE:fvm_lease_button_module>")
    add_dependencies(flashvm_tests_styxrpc_host fvm_lease_button_movie fvm_lease_button_module)
endif()
