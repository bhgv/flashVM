# Copyright (c) 2026 bhgv
# EN: Register only supported native execution; old reference registrations stay archived.
# RU: Регистрировать лишь поддержанное native-исполнение; старые reference-проверки архивны.
if(DVM_RUNTIME_TESTS)
    enable_testing()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/native_arch_cases.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/register_native_tests.py")
    # EN/RU: EditorTargets may register historical probes; do not run unported hosts.
    # EditorTargets может регистрировать старые пробы; неперенесённые host не запускать.
    get_property(historical_tests DIRECTORY PROPERTY TESTS)
    if(historical_tests)
        set_tests_properties(${historical_tests} PROPERTIES DISABLED TRUE LABELS "archived")
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
        add_test(NAME disvm_debug_reload_events COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_debug_reload_events.py" "$<TARGET_FILE:disvm>"
            "$<TARGET_FILE:limbo_dis>" "${u}/module")
        set_tests_properties(disvm_debug_reload_events PROPERTIES TIMEOUT 65 LABELS "native;debugger")
        add_executable(disvm_test_debug_io_deadline "${root}/disVM/tests/debug_io_deadline.c")
        target_include_directories(disvm_test_debug_io_deadline PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(disvm_test_debug_io_deadline PRIVATE Threads::Threads)
        add_test(NAME disvm_debug_io_deadline COMMAND disvm_test_debug_io_deadline)
        set_tests_properties(disvm_debug_io_deadline PROPERTIES TIMEOUT 5 LABELS "native;debugger")
        add_test(NAME disvm_debug_socket_deadline COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_debug_transport_deadline.py" "$<TARGET_FILE:disvm>"
            "$<TARGET_FILE:limbo_dis>" "${u}/module")
        set_tests_properties(disvm_debug_socket_deadline PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77 LABELS "native;debugger")
        if(DVM_RUNTIME_COMPILER)
            # EN/RU: Exercise the real scoped local debugger / Проверка штатного локального отладчика.
            set(local_debug_image "${CMAKE_CURRENT_BINARY_DIR}/limbo-local-debug.dis")
            add_custom_command(OUTPUT "${local_debug_image}"
                COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${local_debug_image}"
                    "${root}/ide/dis/tests/limbo_local_debug.b"
                DEPENDS limbo_dis "${root}/ide/dis/tests/limbo_local_debug.b" ${module_headers}
                VERBATIM)
            add_custom_target(disvm_local_debug_fixture ALL DEPENDS "${local_debug_image}")
            add_dependencies(disvm_local_debug_fixture disvm_native_modules)
            foreach(mode no-jit jit)
                add_test(NAME disvm_local_debug_events_${mode}
                    COMMAND "$<TARGET_FILE:disvm>" "--${mode}" "${local_debug_image}")
                set_tests_properties(disvm_local_debug_events_${mode} PROPERTIES
                    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" TIMEOUT 40 LABELS "native")
            endforeach()
        endif()
        add_test(NAME disvm_limbo_script COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_limbo_script.py" "$<TARGET_FILE:disvm>" "$<TARGET_FILE:limbo_dis>")
        set_tests_properties(disvm_limbo_script PROPERTIES TIMEOUT 65)
        add_executable(disvm_test_iso fixtures/volumes/write_iso.c)
        target_link_libraries(disvm_test_iso PRIVATE archive_static)
        add_test(NAME disvm_native_volumes COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_volumes.py" "$<TARGET_FILE:disvm>"
            "$<TARGET_FILE:limbo_dis>" "${u}/module" "$<TARGET_FILE:disvm_test_iso>")
        set_tests_properties(disvm_native_volumes PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77 LABELS "native")
        execute_process(COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/register_native_tests.py"
            RESULT_VARIABLE native_registration_status OUTPUT_VARIABLE native_registration)
        if(NOT native_registration_status EQUAL 0)
            message(FATAL_ERROR "Cannot register mandatory native acceptance")
        endif()
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/native-only-tests.cmake" "${native_registration}")
        include("${CMAKE_CURRENT_BINARY_DIR}/native-only-tests.cmake")
        add_test(NAME disvm_native_styx_generated_call COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_styx_generated_call.py" "$<TARGET_FILE:disvm>"
            "$<TARGET_FILE:limbo-bootstrap>" "${u}/module")
        set_tests_properties(disvm_native_styx_generated_call PROPERTIES TIMEOUT 120 LABELS "native")
        add_test(NAME disvm_native_limbo_fir_link COMMAND "${PYTHON_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_limbo_link.py" "$<TARGET_FILE:limbo_dis>"
            "$<TARGET_FILE:limbo-bootstrap>" "$<TARGET_FILE:disvm>" "${u}/module"
            "${CMAKE_CURRENT_BINARY_DIR}")
        set_tests_properties(disvm_native_limbo_fir_link PROPERTIES TIMEOUT 60 LABELS "native")
        if(DVM_FIR_SOURCE_COMPILER AND DVM_FIR_COMPILER)
            # EN/RU: Exercise linked FIR branches and rooted table calls / Проверка переходов FIR и вызовов таблиц.
            foreach(mode interpreter jit)
                add_test(NAME disvm_native_fir_table_cfg_${mode} COMMAND "${PYTHON_EXECUTABLE}"
                    "${root}/fir/v1/tests/table_cfg.py" "${DVM_FIR_SOURCE_COMPILER}"
                    "${DVM_FIR_COMPILER}" - "$<TARGET_FILE:disvm>" "${mode}")
                set_tests_properties(disvm_native_fir_table_cfg_${mode} PROPERTIES TIMEOUT 120 LABELS "native")
            endforeach()
        endif()
        foreach(mode no-jit jit)
            add_test(NAME disvm_native_own_limbo_${mode} COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_own_limbo.py" "$<TARGET_FILE:limbo_dis>"
                "$<TARGET_FILE:limbo-bootstrap>" "$<TARGET_FILE:disvm>" "${u}/module"
                "${root}/ide/dis/bridge" "${CMAKE_CURRENT_BINARY_DIR}" "--${mode}")
            set_tests_properties(disvm_native_own_limbo_${mode} PROPERTIES TIMEOUT 60 LABELS "native")
            add_test(NAME disvm_native_loaded_exports_${mode} COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_loaded_exports.py" "$<TARGET_FILE:disvm>"
                "$<TARGET_FILE:limbo-bootstrap>" "--${mode}")
            set_tests_properties(disvm_native_loaded_exports_${mode} PROPERTIES TIMEOUT 60 LABELS "native")
        endforeach()
        if(DVM_TERMINAL_LAUNCH_SDK)
            add_test(NAME disvm_native_styx_managed_load COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/managed-fid/run.py"
                "$<TARGET_FILE:disvm>" "$<TARGET_FILE:limbo-bootstrap>")
            set_tests_properties(disvm_native_styx_managed_load PROPERTIES TIMEOUT 120 LABELS "native")
            set(chain_example "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/run_chain.py")
            set(channel_example "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/run_channel.py")
            add_test(NAME disvm_native_styx_channel_tcp_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>")
            add_test(NAME disvm_native_styx_channel_tcp_jit COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --jit)
            set_tests_properties(disvm_native_styx_channel_tcp_interpreter disvm_native_styx_channel_tcp_jit
                PROPERTIES TIMEOUT 120 LABELS "native")
            add_test(NAME disvm_native_styx_channel_unix_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --unix)
            add_test(NAME disvm_native_styx_channel_unix_jit COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --unix --jit)
            set_tests_properties(disvm_native_styx_channel_unix_interpreter disvm_native_styx_channel_unix_jit
                PROPERTIES TIMEOUT 120 LABELS "native")
            set(channel_pair_example "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/run_channel_pair.py")
            add_test(NAME disvm_native_styx_channel_pair_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_pair_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>")
            add_test(NAME disvm_native_styx_channel_pair_jit COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_pair_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --jit)
            set_tests_properties(disvm_native_styx_channel_pair_interpreter disvm_native_styx_channel_pair_jit
                PROPERTIES TIMEOUT 120 LABELS "native")
            # EN: Isolate mixed selection and post-return channel lifetimes on TCP.
            # RU: Проверять смешанный ALT и каналы после возврата отдельно через TCP.
            set(channel_lifetime_example "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/run_channel_lifetime.py")
            foreach(channel_case mixed result recursive bridge)
                add_test(NAME disvm_native_styx_channel_${channel_case}_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                    "${channel_lifetime_example}" ${channel_case} --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>")
                add_test(NAME disvm_native_styx_channel_${channel_case}_jit COMMAND "${PYTHON_EXECUTABLE}"
                    "${channel_lifetime_example}" ${channel_case} --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --jit)
                set_tests_properties(disvm_native_styx_channel_${channel_case}_interpreter disvm_native_styx_channel_${channel_case}_jit
                    PROPERTIES TIMEOUT 120 LABELS "native")
            endforeach()
            set(channel_recovery_example "${CMAKE_CURRENT_SOURCE_DIR}/../examples/remote-scalar/run_channel_recovery.py")
            add_test(NAME disvm_native_styx_channel_recovery_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_recovery_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>")
            add_test(NAME disvm_native_styx_channel_recovery_jit COMMAND "${PYTHON_EXECUTABLE}"
                "${channel_recovery_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --jit)
            set_tests_properties(disvm_native_styx_channel_recovery_interpreter disvm_native_styx_channel_recovery_jit
                PROPERTIES TIMEOUT 120 LABELS "native")
            add_test(NAME disvm_native_styx_chain_tcp_interpreter COMMAND "${PYTHON_EXECUTABLE}"
                "${chain_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" local)
            add_test(NAME disvm_native_styx_chain_tcp_jit COMMAND "${PYTHON_EXECUTABLE}"
                "${chain_example}" --runtime "$<TARGET_FILE:disvm>" --limbo "$<TARGET_FILE:limbo-bootstrap>" --jit local)
            set_tests_properties(disvm_native_styx_chain_tcp_interpreter disvm_native_styx_chain_tcp_jit
                PROPERTIES TIMEOUT 120 LABELS "native")
        endif()
        # EN/RU: Keep intentional broken-code controls native; no reference execution.
        # Намеренные broken-code контроли остаются native, без reference-исполнения.
        foreach(control retirement_storage cancel_generation killwait_seal owner_monitor remote_managed guest_proxy network_proxy proxy_churn routed_results proxy_retirement proxy_handoffs)
            set(control_flags)
            if(control STREQUAL "network_proxy" OR control STREQUAL "proxy_churn" OR control STREQUAL "routed_results" OR control STREQUAL "proxy_retirement" OR control STREQUAL "proxy_handoffs")
                list(APPEND control_flags --controls-only)
            endif()
            add_test(NAME disvm_control_${control} COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_${control}.py" "$<TARGET_FILE:disvm>"
                "$<TARGET_FILE:limbo-bootstrap>" "${u}/module" ${control_flags})
            # EN/RU: Whole-network controls include many separate bounded real-VM cases under TSan.
            # Whole-network controls содержат много отдельных bounded real-VM cases под TSan.
            set(control_budget 180)
            if(control STREQUAL "network_proxy")
                set(control_budget 360)
            endif()
            set_tests_properties(disvm_control_${control} PROPERTIES TIMEOUT ${control_budget} LABELS "native")
        endforeach()
        if(CMAKE_C_FLAGS MATCHES "-fsanitize=thread")
            add_test(NAME disvm_control_namespace_scalar COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_namespace.py" "$<TARGET_FILE:disvm>"
                "$<TARGET_FILE:limbo-bootstrap>" "${u}/module" --controls-only)
            set_tests_properties(disvm_control_namespace_scalar PROPERTIES TIMEOUT 120 LABELS "native")
            add_test(NAME disvm_control_late_reply_race COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/test_late_reply.py" "$<TARGET_FILE:disvm>"
                "$<TARGET_FILE:limbo-bootstrap>" "${u}/module" --race-control)
            set_tests_properties(disvm_control_late_reply_race PROPERTIES TIMEOUT 180 LABELS "native")
        endif()
    endif()
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/UnibusTests.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProviderModuleTests.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LaunchContextTests.cmake")
