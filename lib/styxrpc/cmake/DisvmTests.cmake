# Copyright (c) 2026 bhgv
# EN: Exercise the documented bidirectional RPC scenarios with actual DisVM processes.
# RU: Проверка документированных двусторонних RPC-сценариев в настоящих процессах DisVM.
set(disvm_examples "${CMAKE_CURRENT_SOURCE_DIR}/examples/disvm")
set(disvm_runtime "${STYXRPC_DISVM_BUILD}/disvm")
# EN: Prefer the host's explicit compiler, otherwise preserve the SDK default.
# RU: Указанный компилятор имеет приоритет. По умолчанию использовать SDK.
if(STYXRPC_DISVM_LIMBO)
    set(disvm_limbo "${STYXRPC_DISVM_LIMBO}")
else()
    set(disvm_limbo "${STYXRPC_DISVM_BUILD}/bootstrap/limbo-bootstrap")
endif()
set(disvm_upstream_modules "${STYXRPC_DISVM_SOURCE}/upstream/module")
set(disvm_native_modules "${STYXRPC_DISVM_SOURCE}/module")
foreach(required_path IN ITEMS "${disvm_runtime}" "${disvm_limbo}"
        "${disvm_upstream_modules}/sys.m" "${disvm_native_modules}/vfsnative.m")
    if(NOT EXISTS "${required_path}")
        message(FATAL_ERROR "Missing DisVM integration test input: ${required_path}")
    endif()
endforeach()
set(disvm_command "${PYTHON_EXECUTABLE}")
set(disvm_common --runtime "${disvm_runtime}" --limbo "${disvm_limbo}")

if(STYXRPC_FLASHVM_TOOLS)
    if(NOT STYXRPC_FLASHVM_PLAYER)
        message(FATAL_ERROR "Compiled pair tests require STYXRPC_FLASHVM_PLAYER")
    endif()
    set(tool_args)
    foreach(tool IN ITEMS "as2;as2/as2_viewc" "fir;fir/fir1" "fir-opt;fir/fir1_opt" "swl;linker/swl")
        list(GET tool 0 flag)
        list(GET tool 1 executable)
        set(path "${STYXRPC_FLASHVM_TOOLS}/${executable}")
        # EN: The workspace CMake build puts the AS2 compiler in its view subdirectory.
        # RU: В сборке workspace через CMake компилятор AS2 находится в подкаталоге view.
        if(flag STREQUAL "as2" AND NOT EXISTS "${path}")
            set(path "${STYXRPC_FLASHVM_TOOLS}/as2/view/as2_viewc")
        endif()
        if(NOT EXISTS "${path}")
            message(FATAL_ERROR "Missing compiled pair test tool: ${path}")
        endif()
        list(APPEND tool_args "--${flag}" "${path}")
    endforeach()
    # EN/RU: Independent Flex input, generated only when that SDK is supplied.
# Независимый тест Flex генерируется при наличии соответствующего SDK.
set(STYXRPC_FLASHVM_INTERFACE_MOVIE "" CACHE FILEPATH "Externally source-built CellMovie.swf")
if(STYXRPC_FLASHVM_PLAYER AND NOT STYXRPC_FLASHVM_INTERFACE_MOVIE AND DEFINED ENV{FLEX_HOME})
    set(STYXRPC_FLASHVM_INTERFACE_MOVIE "${CMAKE_CURRENT_BINARY_DIR}/generated-cells/CellMovie.swf")
    add_custom_target(styxrpc_cell_movie ALL
        COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/fixtures/avm2/build-cell.sh"
            "${CMAKE_CURRENT_BINARY_DIR}/generated-cells" VERBATIM)
endif()
if(STYXRPC_FLASHVM_PLAYER AND NOT STYXRPC_FLASHVM_INTERFACE_MOVIE)
    message(STATUS "CellMovie interface tests disabled: configure FLEX_HOME or STYXRPC_FLASHVM_INTERFACE_MOVIE")
endif()

foreach(mode IN ITEMS interpreter jit)
        set(mode_args)
        if(mode STREQUAL "jit")
            list(APPEND mode_args --jit)
        endif()
        foreach(transport IN ITEMS unix tcp)
            set(transport_args)
            if(transport STREQUAL "tcp")
                list(APPEND transport_args --tcp)
            endif()
            foreach(profile IN ITEMS cancel-int-ref cancel-ref-port cancel-dis-call live-values live-stage
                    mixed named named-buffer named-adt named-field aggregate pick-record table-access nested-record inline-record
                    reenter result-channels modref modref-reverse typed module-channel live-dis asinc-vfs asinc-chan private-channel
                    cancel-dis-channel cancel-vfs-read cancel-vfs-write cancel-vfs-control cancel-dis-setup
                    cancel-channel-setup cancel-cell-setup execute publish nodes positioned withdraw dirlive rebind)
                string(REGEX REPLACE "^cancel-" "" profile_name "${profile}")
                set(test_name "styxrpc-native-${profile_name}-${mode}-${transport}")
                add_test(NAME "${test_name}"
                    COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/mixed_pair.py"
                        ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --player "${STYXRPC_FLASHVM_PLAYER}"
                        ${tool_args} ${mode_args} ${transport_args} "--${profile}")
                # EN: Each compiled pair runs two VM processes concurrently.
                # RU: В каждой паре одновременно работают два процесса VM.
                set_tests_properties("${test_name}" PROPERTIES TIMEOUT 70 PROCESSORS 2)
                # EN: Keep the 600 ms cancellation check independent of competing CTest workloads.
                # RU: Проверить отмену за 600 мс без конкурирующих нагрузок CTest.
                if(profile STREQUAL "cancel-dis-call")
                    set_tests_properties("${test_name}" PROPERTIES RUN_SERIAL TRUE)
                endif()
            endforeach()
        endforeach()
    endforeach()
endif()

set(embedded_player_args)
if(STYXRPC_FLASHVM_CELL_GENERATOR AND
        (NOT EXISTS "${STYXRPC_FLASHVM_CELL_GENERATOR}" OR NOT EXISTS "${STYXRPC_FLASHVM_PLAYER}"))
    message(FATAL_ERROR "Generated live-cell tests require flashvm_tests_avm2_worker_values and STYXRPC_FLASHVM_PLAYER")
endif()
if(STYXRPC_FLASHVM_CELL_GENERATOR)
    add_test(NAME styxrpc-avm2-cell-generator
        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/cell_generator.py"
            "${STYXRPC_FLASHVM_CELL_GENERATOR}")
    set_tests_properties(styxrpc-avm2-cell-generator PROPERTIES TIMEOUT 60)
endif()
if(STYXRPC_FLASHVM_TOOLS)
    list(APPEND embedded_player_args --player "${STYXRPC_FLASHVM_PLAYER}" ${tool_args})
endif()
if(STYXRPC_FLASHVM_STATIC_CELL_MOVIE AND
        (NOT STYXRPC_FLASHVM_PLAYER OR NOT EXISTS "${STYXRPC_FLASHVM_STATIC_CELL_MOVIE}"))
    message(FATAL_ERROR "Static cell tests require the Flex-built movie and STYXRPC_FLASHVM_PLAYER")
endif()
if(STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE AND
        (NOT STYXRPC_FLASHVM_PLAYER OR NOT EXISTS "${STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE}"))
    message(FATAL_ERROR "Source asinc tests require native Cells.swf and STYXRPC_FLASHVM_PLAYER")
endif()

foreach(mode IN ITEMS interpreter jit)
    set(mode_args)
    if(mode STREQUAL "jit")
        list(APPEND mode_args --jit)
    endif()
    foreach(transport IN ITEMS unix tcp)
        set(transport_args)
        if(transport STREQUAL "tcp")
            list(APPEND transport_args --tcp)
        endif()
        if(STYXRPC_FLASHVM_PLAYER)
            # EN: Keep generated movies independent of the authored Flex interface fixture.
            # RU: Проверить генератор отдельно от авторского примера с интерфейсом Flex.
            if(STYXRPC_FLASHVM_CELL_GENERATOR)
                foreach(version IN ITEMS 9 37 43)
                    set(test_name "styxrpc-avm2-cells-swf${version}-${mode}-${transport}")
                    add_test(NAME "${test_name}"
                        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/avm2_cells.py"
                            ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --player "${STYXRPC_FLASHVM_PLAYER}"
                            --generator "${STYXRPC_FLASHVM_CELL_GENERATOR}" --swf-version "${version}"
                            ${mode_args} ${transport_args})
                    set_tests_properties("${test_name}" PROPERTIES TIMEOUT 60 PROCESSORS 2)
                endforeach()
            endif()
            set(test_name "styxrpc-avm2-interfaces-${mode}-${transport}")
            add_test(NAME "${test_name}"
                COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/avm2_cells.py"
                    ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --player "${STYXRPC_FLASHVM_PLAYER}"
                    --interface-movie "${STYXRPC_FLASHVM_INTERFACE_MOVIE}"
                    ${mode_args} ${transport_args})
            set_tests_properties("${test_name}" PROPERTIES TIMEOUT 60)
            if(NOT STYXRPC_FLASHVM_INTERFACE_MOVIE)
                set_tests_properties("${test_name}" PROPERTIES DISABLED TRUE)
            endif()

            if(STYXRPC_FLASHVM_STATIC_CELL_MOVIE)
                set(test_name "styxrpc-avm2-class-cells-${mode}-${transport}")
                add_test(NAME "${test_name}"
                    COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/avm2_cells.py"
                        ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --player "${STYXRPC_FLASHVM_PLAYER}"
                        --interface-movie "${STYXRPC_FLASHVM_STATIC_CELL_MOVIE}"
                        --cancel --typed-cells --worker-classes --worker-arrays ${mode_args} ${transport_args})
                set_tests_properties("${test_name}" PROPERTIES TIMEOUT 90)
            endif()
            if(STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE)
                set(test_name "styxrpc-avm2-source-asinc-${mode}-${transport}")
                add_test(NAME "${test_name}"
                    COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/avm2_cells.py"
                        ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --player "${STYXRPC_FLASHVM_PLAYER}"
                        --interface-movie "${STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE}" --source-asinc
                        --cancel --typed-cells --worker-classes --worker-arrays ${mode_args} ${transport_args})
                set_tests_properties("${test_name}" PROPERTIES TIMEOUT 90)
            endif()
        endif()
        add_test(NAME "styxrpc-disvm-deferred-${mode}-${transport}"
            COMMAND "${disvm_command}" "${disvm_examples}/deferred.py" ${disvm_common}
                --device "$<TARGET_FILE:styxrpc-deferred-device>" --module "${disvm_upstream_modules}"
                --native-module "${disvm_native_modules}" ${mode_args} ${transport_args})
        set_tests_properties("styxrpc-disvm-deferred-${mode}-${transport}" PROPERTIES TIMEOUT 45)
        set(test_name "styxrpc-disvm-embedded-interface-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/dis_interface.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --device "$<TARGET_FILE:styxrpc-embedded-interface-device>"
                --fetch "$<TARGET_FILE:styxrpc-fetch-interface>" ${embedded_player_args} ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        set(test_name "styxrpc-disvm-live-stage-sdk-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/live_stage_sdk.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-live-stage-client>"
                ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        set(test_name "styxrpc-disvm-named-buffer-sdk-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/named_buffer_sdk.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-named-buffer-sdk>"
                ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        if(STYXRPC_FLASHVM_TOOLS)
            set(test_name "styxrpc-diagnostics-${mode}-${transport}")
            add_test(NAME "${test_name}"
                COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/diagnostics_pair.py"
                    ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-named-buffer-sdk>"
                    --reenter-driver "$<TARGET_FILE:styxrpc-reenter-sdk>"
                    --player "${STYXRPC_FLASHVM_PLAYER}" ${tool_args} ${mode_args} ${transport_args})
            # EN: Diagnostics repeat the compiled pair with tracing enabled.
            # RU: Диагностика повторяет парный запуск с трассировкой.
            set_tests_properties("${test_name}" PROPERTIES TIMEOUT 85 PROCESSORS 2)
        endif()
        set(test_name "styxrpc-disvm-reenter-sdk-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/live_stage_sdk.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-reenter-sdk>"
                --reenter ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        set(test_name "styxrpc-disvm-result-channels-sdk-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${disvm_examples}/channel_results.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --device "$<TARGET_FILE:styxrpc-channel-results-device>"
                ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        set(test_name "styxrpc-disvm-channel-admission-${mode}-${transport}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/channel_admission.py" ${disvm_common}
                --source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-routed-client>"
                ${mode_args} ${transport_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 65)
    endforeach()
    add_test(NAME styxrpc-disvm-mutations-${mode}
        COMMAND "${disvm_command}" "${disvm_examples}/mutations.py" ${disvm_common}
            --module "${disvm_upstream_modules}" --device "$<TARGET_FILE:styxrpc-mutable-device>"
            ${mode_args})
    set_tests_properties(styxrpc-disvm-mutations-${mode} PROPERTIES TIMEOUT 50)
    add_test(NAME styxrpc-disvm-load-${mode}
        COMMAND "${disvm_command}" "${disvm_examples}/run.py" ${disvm_common}
            --module "${disvm_upstream_modules}" --device "$<TARGET_FILE:styxrpc-device>"
            ${mode_args})
    add_test(NAME styxrpc-disvm-shared-cell-${mode}
        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/examples/shared-cell/run.py"
            --host "$<TARGET_FILE:styxrpc-shared-cell>" --disvm "${disvm_runtime}"
            --limbo "${disvm_limbo}" --system-modules "${disvm_upstream_modules}"
            --native-modules "${disvm_native_modules}" --limbo-sources "${STYXRPC_DISVM_SOURCE}/limbo"
            ${mode_args})
    set_tests_properties(styxrpc-disvm-shared-cell-${mode} PROPERTIES TIMEOUT 45)
    add_test(NAME styxrpc-disvm-channels-${mode}
        COMMAND "${disvm_command}" "${disvm_examples}/run.py" ${disvm_common}
            --module "${disvm_upstream_modules}" --device "$<TARGET_FILE:styxrpc-channel-device>"
            --channels ${mode_args})
endforeach()
add_test(NAME styxrpc-disvm-launch
    COMMAND "${disvm_command}" "${disvm_examples}/launch.py" ${disvm_common}
        --module "${disvm_native_modules}" --driver "$<TARGET_FILE:styxrpc-launch>")
add_test(NAME styxrpc-disvm-named
    COMMAND "${disvm_command}" "${disvm_examples}/named.py" ${disvm_common}
        --module "${disvm_upstream_modules}" --native-module "${disvm_native_modules}"
        --driver "$<TARGET_FILE:styxrpc-named>")
add_test(NAME styxrpc-disvm-routed
    COMMAND "${disvm_command}" "${disvm_examples}/routed.py" ${disvm_common}
        --disvm-source "${STYXRPC_DISVM_SOURCE}" --driver "$<TARGET_FILE:styxrpc-routed-client>")

if(STYXRPC_FLASHVM_TEST_HOST)
    if(NOT EXISTS "${STYXRPC_FLASHVM_TEST_HOST}")
        message(FATAL_ERROR "Missing FlashVM bridge test host: ${STYXRPC_FLASHVM_TEST_HOST}")
    endif()
    foreach(direction IN ITEMS flash-to-dis dis-to-flash)
        foreach(mode IN ITEMS interpreter jit)
            set(mode_args)
            if(mode STREQUAL "jit")
                list(APPEND mode_args --jit)
            endif()
            foreach(profile IN ITEMS scalar managed ref graph hybrid channel channel-args channel-incoming channel-delegated channel-pid-graph channel-pid-result object-image module-load playback playback-movies)
                if(((profile STREQUAL "channel-args" OR profile STREQUAL "channel-delegated" OR profile STREQUAL "channel-pid-graph" OR profile STREQUAL "module-load")
                        AND NOT direction STREQUAL "flash-to-dis") OR
                   ((profile STREQUAL "channel-incoming" OR profile STREQUAL "channel-pid-result" OR profile STREQUAL "object-image" OR profile STREQUAL "playback" OR profile STREQUAL "playback-movies")
                        AND NOT direction STREQUAL "dis-to-flash"))
                    continue()
                endif()
                set(profile_args)
                set(prefix "")
                if(profile STREQUAL "ref")
                    set(prefix "ref-")
                    set(profile_args --refs)
                elseif(NOT profile STREQUAL "scalar")
                    set(prefix "${profile}-")
                    set(profile_args "--${profile}")
                endif()
                set(test_name "styxrpc-${prefix}${direction}-${mode}")
                add_test(NAME "${test_name}"
                    COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                        ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
                        --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction "${direction}" ${profile_args} ${mode_args})
                set_tests_properties("${test_name}" PROPERTIES TIMEOUT 75 LABELS "flashvm-g8-local")
                # EN: Keep the existing module-load TCP test name registered below.
                # RU: Сохранить прежнее имя проверки module-load через TCP ниже.
                if(NOT profile STREQUAL "module-load")
                    add_test(NAME "${test_name}-tcp"
                        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                            ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
                            --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction "${direction}"
                            ${profile_args} ${mode_args} --tcp)
                    set_tests_properties("${test_name}-tcp" PROPERTIES TIMEOUT 75 LABELS "flashvm-g8-local")
                endif()
            endforeach()
        endforeach()
    endforeach()
    foreach(mode IN ITEMS interpreter jit)
        set(mode_args)
        if(mode STREQUAL "jit")
            list(APPEND mode_args --jit)
        endif()
        add_test(NAME "styxrpc-flashvm-launch-${mode}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
                --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction launch ${mode_args})
        set_tests_properties("styxrpc-flashvm-launch-${mode}" PROPERTIES TIMEOUT 75)
        add_test(NAME "styxrpc-flashvm-launch-${mode}-tcp"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
                --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction launch --tcp ${mode_args})
        set_tests_properties("styxrpc-flashvm-launch-${mode}-tcp" PROPERTIES TIMEOUT 45)
        add_test(NAME "styxrpc-flashvm-library-${mode}-tcp"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
                --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction flash-to-dis --module-load --tcp ${mode_args})
        set_tests_properties("styxrpc-flashvm-library-${mode}-tcp" PROPERTIES TIMEOUT 45)
        set_tests_properties("styxrpc-flashvm-launch-${mode}" "styxrpc-flashvm-launch-${mode}-tcp"
            "styxrpc-flashvm-library-${mode}-tcp" PROPERTIES LABELS "flashvm-g8-local")
    endforeach()
    add_test(NAME styxrpc-flashvm-vfs
        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
            ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
            --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction vfs --device "$<TARGET_FILE:styxrpc-device>")
    add_test(NAME styxrpc-flashvm-vfs-tcp
        COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
            ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}"
            --flash-host "${STYXRPC_FLASHVM_TEST_HOST}" --direction vfs --tcp --device "$<TARGET_FILE:styxrpc-device>")
    set_tests_properties(styxrpc-flashvm-vfs styxrpc-flashvm-vfs-tcp
        PROPERTIES TIMEOUT 45 LABELS "flashvm-g8-local")
endif()


foreach(presentation IN ITEMS player window terminal terminal-window debug)
    if(presentation MATCHES "window$")
        set(paired_player "${STYXRPC_FLASHVM_WINDOW_PLAYER}")
    else()
        set(paired_player "${STYXRPC_FLASHVM_PLAYER}")
    endif()
    if(NOT paired_player)
        continue()
    endif()
    if(NOT EXISTS "${paired_player}")
        message(FATAL_ERROR "Missing paired FlashVM ${presentation}: ${paired_player}")
    endif()
    foreach(mode IN ITEMS interpreter jit)
        set(mode_args)
        if(mode STREQUAL "jit")
            list(APPEND mode_args --jit)
        endif()
        set(test_name "styxrpc-native-${presentation}-${mode}")
        add_test(NAME "${test_name}"
            COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --flash-host "${paired_player}"
                --direction "native-${presentation}" ${mode_args})
        set_tests_properties("${test_name}" PROPERTIES TIMEOUT 45)
        if(presentation STREQUAL "player" OR presentation STREQUAL "debug")
            add_test(NAME "${test_name}-tcp"
                COMMAND "${disvm_command}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flashvm/run.py"
                    ${disvm_common} --source "${STYXRPC_DISVM_SOURCE}" --flash-host "${paired_player}"
                    --direction "native-${presentation}" --tcp ${mode_args})
            set_tests_properties("${test_name}-tcp" PROPERTIES TIMEOUT 45)
        endif()
        if(presentation MATCHES "window$")
            set_tests_properties("${test_name}" PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
        endif()
    endforeach()
endforeach()
