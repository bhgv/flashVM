# Copyright (c) 2026 bhgv
# EN: Optional hosted VM bridge using an independently installed StyxRpc SDK.
# RU: Хостовый мост VM с отдельно установленным SDK StyxRpc.

# EN: Link a target executable to check the optional Ropen iounit test wrapper.
# RU: Проверить линковку целевой программы с необязательной обёрткой iounit Ropen.
function(fvm_check_styx_loader_wrap)
    include(CheckCXXSourceCompiles)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE EXECUTABLE)
    list(APPEND CMAKE_REQUIRED_LIBRARIES "-Wl,--wrap=convS2M")
    check_cxx_source_compiles("int main() { return 0; }" FVM_STYX_LOADER_WRAP)
endfunction()

set(fvm_styxrpc_default OFF)
set(fvm_styxrpc_source_build OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND FVM_ENABLE_OS_PORTS)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND
            CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64|aarch64|arm64|riscv64|rv64)$")
        set(fvm_styxrpc_default ON)
        set(fvm_styxrpc_source_build ON)
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(i[3-6]86|x86|arm|armv7[a-z]*|riscv32|rv32)$")
        set(fvm_styxrpc_source_build ON)
    endif()
endif()
option(FVM_ENABLE_STYXRPC "Build the hosted libstyxrpc bridge" ${fvm_styxrpc_default})
if(FVM_ENABLE_STYXRPC)
    find_package(StyxRpc CONFIG QUIET)
    if(NOT TARGET StyxRpc::launch AND NOT StyxRpc_FOUND AND fvm_styxrpc_source_build)
        add_subdirectory(cmake/styx_sdk EXCLUDE_FROM_ALL)
    endif()
    if(NOT TARGET StyxRpc::launch OR NOT TARGET StyxRpc::serve)
        message(FATAL_ERROR "The FlashVM bridge needs a hosted StyxRpc SDK or a supported Linux source build")
    endif()
    target_sources(flashvm PRIVATE src/styxrpc/scalar.c src/styxrpc/managed.c src/styxrpc/managed_values.c src/styxrpc/managed_schema.c src/styxrpc/managed_refs.c src/styxrpc/ref_slots.cpp
        src/styxrpc/graph.c src/styxrpc/graph_refs.c src/styxrpc/hybrid.c src/styxrpc/hybrid_handle.cpp
        src/styxrpc/channel_import.c src/styxrpc/channel_methods.c src/styxrpc/channel_values.c src/styxrpc/channel_delegate.c src/styxrpc/channel_handle.cpp
        src/styxrpc/channel_live_fields.c
        src/styxrpc/channel_export.c src/styxrpc/channel_output.c src/styxrpc/channel_local.c src/styxrpc/channel_lend.c src/styxrpc/channel_handler.c
        src/styxrpc/channel_local_state.c src/styxrpc/channel_publication.c src/styxrpc/channel_mailbox.c
        src/styxrpc/channel_pid_mailbox.c src/styxrpc/channel_result_endpoint.c src/styxrpc/channel_select.c
        src/styxrpc/session.c src/styxrpc/session_status.c src/styxrpc/session_vfs.c src/styxrpc/session_paths.c src/styxrpc/session_calls.c src/styxrpc/session_exec.c
        src/styxrpc/session_modules.c src/styxrpc/session_sparse.cpp src/styxrpc/session_messages.c src/styxrpc/session_channel.c src/styxrpc/session_named_channel.cpp src/styxrpc/session_named_values.cpp src/styxrpc/session_named_refs.cpp
        src/styxrpc/session_named_class.cpp src/styxrpc/session_named_class_view.cpp src/styxrpc/session_named_offers.cpp
        src/styxrpc/session_srecord.cpp src/styxrpc/session_srecord_view.cpp
        src/styxrpc/session_message_types.c src/styxrpc/session_publish_messages.c
        src/styxrpc/session_named_structured.cpp src/styxrpc/session_named_attach.cpp src/styxrpc/module_ref_carrier.cpp src/styxrpc/session_named_member_ops.cpp
        src/styxrpc/session_named_members.cpp src/styxrpc/session_named_member_data.cpp src/styxrpc/session_named_snapshot.cpp src/styxrpc/session_named_vector.cpp src/styxrpc/session_module_refs.cpp src/styxrpc/session_nodes.cpp
        src/styxrpc/filesystem.c src/styxrpc/pcm.c src/styxrpc/pcm_queue.c src/styxrpc/variable.c src/styxrpc/variable_ref_adapter.c src/styxrpc/variable_ref_identity.cpp src/styxrpc/object_image.c src/styxrpc/module_import.c src/styxrpc/module_info.c src/styxrpc/wire_wait.c
        src/styxrpc/playback.c src/styxrpc/playback_debug.c src/styxrpc/playback_reload.c
        src/styxrpc/playback_project.c src/styxrpc/playback_sources.c src/styxrpc/playback_abc.c
        src/styxrpc/playback_debug_tasks.c src/styxrpc/playback_snapshot.c src/styxrpc/playback_points.c
        src/styxrpc/player_services.c src/styxrpc/movie_load.c src/styxrpc/movie_stream.c src/styxrpc/movie_requests.c
        src/styxrpc/os.c src/styxrpc/os_file_data.c src/styxrpc/os_open.c src/styxrpc/worker_vfs.c
        src/styxrpc/worker_record.cpp src/styxrpc/local_channels.cpp
        ports/styxrpc_stats_port.c)
    set_property(SOURCE src/avm2/host_bindings.cpp src/avm2/channel_bindings.cpp src/avm2/extension_methods.cpp
        APPEND PROPERTY COMPILE_DEFINITIONS FVM_STYXRPC_CHANNEL_IDENTITY)
    target_link_libraries(flashvm PUBLIC StyxRpc::launch StyxRpc::serve)
    add_library(flashvm_styxrpc ALIAS flashvm)
    if(FVM_ENABLE_OS_PORTS)
        target_sources(flashvm PRIVATE src/styxrpc/pcm_async.c src/styxrpc/pcm_queue_worker.c)
    endif()
    if(UNIX AND NOT ANDROID AND FVM_ENABLE_OS_PORTS)
        set(FVM_HAS_LOCAL_STYX_CHANNELS ON)
        target_compile_definitions(flashvm PRIVATE FVM_STYXRPC_LOCAL_CHANNELS)
    endif()
    if(UNIX AND NOT ANDROID AND TARGET Styx::bidir)
        add_executable(flashvm_styx_player src/styxrpc/player_main.c src/styxrpc/player_view.c
            src/styxrpc/player_terminal.c src/styxrpc/player_terminal_avm2.cpp src/styxrpc/player_peer.c src/styxrpc/player_loop.c
            src/styxrpc/player_backtrace.c src/styxrpc/player_crash_reports.c src/styxrpc/player_crash_watch.c src/styxrpc/player_crash_symbols.c
            src/styxrpc/player_help_history.c
            src/styxrpc/player_pcm_capture.c src/styxrpc/player_pcm_resample.c src/styxrpc/player_microphone.c src/styxrpc/player_audio.c src/styxrpc/player_audio_script.c src/styxrpc/player_audio_child.c
            src/styxrpc/player_camera.c src/styxrpc/player_camera_capture.c
            src/styxrpc/player_input.c src/styxrpc/player_input_worker.c src/styxrpc/player_input_delivery.c
            src/styxrpc/player_input_route.c src/styxrpc/player_input_terminal.c src/styxrpc/player_asset_text.c src/styxrpc/player_native_source.c
            "${CMAKE_CURRENT_LIST_DIR}/../../common/debug/ide_native_report.c")
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            target_compile_options(flashvm PRIVATE -g1 -fno-omit-frame-pointer -fno-optimize-sibling-calls)
            target_compile_options(flashvm_styx_player PRIVATE -g1 -fno-omit-frame-pointer -fno-optimize-sibling-calls)
            target_link_libraries(flashvm_styx_player PRIVATE ${CMAKE_DL_LIBS})
        endif()
        if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
            target_sources(flashvm_styx_player PRIVATE src/styxrpc/player_catalog.cpp)
            target_compile_definitions(flashvm_styx_player PRIVATE FVM_STYXRPC_RASTER)
            if(FVM_ENABLE_RENDER_JOBS)
                target_compile_definitions(flashvm_styx_player PRIVATE FVM_STYXRPC_ASYNC_RASTER)
            endif()
        endif()
        target_link_libraries(flashvm_styx_player PRIVATE flashvm_styxrpc Styx::bidir)
        install(TARGETS flashvm_styx_player RUNTIME DESTINATION bin)
    endif()
    if(FVM_BUILD_TESTS)
        add_executable(flashvm_tests_styxrpc_host tests/styxrpc_host.c tests/styxrpc/managed.c
            tests/styxrpc/launch.c tests/styxrpc/vfs.c tests/styxrpc/refs.c tests/styxrpc/graph.c
            tests/styxrpc/hybrid.c tests/styxrpc/channel.c tests/styxrpc/channel-service.c tests/styxrpc/channel-args.c
            tests/styxrpc/channel-incoming.c tests/styxrpc/channel-delegated.c tests/styxrpc/channel-pid-graph.c
            tests/styxrpc/channel-mailbox.c tests/styxrpc/channel-pid-result.c tests/styxrpc/object-module.c
            tests/styxrpc/playback.c tests/styxrpc/movie-assets.c tests/styxrpc/module-lease.cpp)
        if(UNIX AND NOT ANDROID AND TARGET Styx::bidir)
            add_executable(flashvm_tests_paired_audio tests/styxrpc/player-audio.c src/styxrpc/player_audio.c src/styxrpc/player_audio_script.c src/styxrpc/player_audio_child.c)
            target_link_libraries(flashvm_tests_paired_audio PRIVATE flashvm_styxrpc)
            set_property(TARGET flashvm_tests_paired_audio PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_paired_audio COMMAND flashvm_tests_paired_audio)
            # EN/RU: Exercise the real DisVM device publication, not just a worker double.
            set(paired_media "${CMAKE_CURRENT_LIST_DIR}/../../disVM/native/media")
            add_executable(flashvm_tests_paired_audio_wire tests/styxrpc/player-audio-wire.c
                src/styxrpc/player_audio.c src/styxrpc/player_audio_script.c src/styxrpc/player_audio_child.c
                "${paired_media}/pcm_stream.c" "${paired_media}/pcm_tree.c"
                "${paired_media}/pcm_queue_fid.c" "${paired_media}/tests/fake.c")
            target_include_directories(flashvm_tests_paired_audio_wire PRIVATE "${paired_media}")
            target_link_libraries(flashvm_tests_paired_audio_wire PRIVATE flashvm_styxrpc)
            set_property(TARGET flashvm_tests_paired_audio_wire PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_paired_audio_wire COMMAND flashvm_tests_paired_audio_wire)
            set_tests_properties(flashvm_tests_paired_audio_wire PROPERTIES TIMEOUT 20)
            add_executable(flashvm_tests_paired_microphone_wire tests/styxrpc/player-microphone-wire.c
                src/styxrpc/player_microphone.c src/styxrpc/player_pcm_capture.c src/styxrpc/player_pcm_resample.c
                src/styxrpc/player_audio.c src/styxrpc/player_audio_script.c src/styxrpc/player_audio_child.c
                "${paired_media}/pcm_stream.c" "${paired_media}/pcm_tree.c" "${paired_media}/pcm_queue_fid.c")
            target_include_directories(flashvm_tests_paired_microphone_wire PRIVATE "${paired_media}")
            target_link_libraries(flashvm_tests_paired_microphone_wire PRIVATE flashvm_styxrpc)
            set_property(TARGET flashvm_tests_paired_microphone_wire PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_paired_microphone_wire COMMAND flashvm_tests_paired_microphone_wire)
            set_tests_properties(flashvm_tests_paired_microphone_wire PROPERTIES TIMEOUT 20)
            add_executable(flashvm_tests_paired_camera_wire tests/styxrpc/player-camera-wire.cpp
                src/styxrpc/player_camera.c src/styxrpc/player_camera_capture.c
                "${paired_media}/camera_tree.c" "${paired_media}/tests/camera_fixture.c")
            target_include_directories(flashvm_tests_paired_camera_wire PRIVATE "${paired_media}" "${paired_media}/tests")
            target_link_libraries(flashvm_tests_paired_camera_wire PRIVATE flashvm_styxrpc)
            set_target_properties(flashvm_tests_paired_camera_wire PROPERTIES C_STANDARD 99 CXX_STANDARD 98)
            add_test(NAME flashvm_tests_paired_camera_wire COMMAND flashvm_tests_paired_camera_wire)
            set_tests_properties(flashvm_tests_paired_camera_wire PROPERTIES TIMEOUT 25)
            add_executable(flashvm_tests_paired_input_wire tests/styxrpc/player-input-wire.cpp
                src/styxrpc/player_input.c src/styxrpc/player_input_worker.c src/styxrpc/player_input_delivery.c
                "${paired_media}/input_tree.c" "${paired_media}/tests/input_fixture.c")
            target_include_directories(flashvm_tests_paired_input_wire PRIVATE "${paired_media}" "${paired_media}/tests")
            target_link_libraries(flashvm_tests_paired_input_wire PRIVATE flashvm_styxrpc)
            set_target_properties(flashvm_tests_paired_input_wire PROPERTIES C_STANDARD 99 CXX_STANDARD 98)
            add_test(NAME flashvm_tests_paired_input_wire COMMAND flashvm_tests_paired_input_wire)
            set_tests_properties(flashvm_tests_paired_input_wire PROPERTIES TIMEOUT 25)
            add_executable(flashvm_paired_avm2_input_provider tests/styxrpc/paired-avm2-input-provider.c
                "${paired_media}/input_tree.c")
            target_include_directories(flashvm_paired_avm2_input_provider PRIVATE "${paired_media}")
            target_link_libraries(flashvm_paired_avm2_input_provider PRIVATE flashvm_styxrpc)
            set_property(TARGET flashvm_paired_avm2_input_provider PROPERTY C_STANDARD 99)
            add_executable(flashvm_paired_input_route_provider tests/styxrpc/paired-input-route-provider.c
                "${paired_media}/input_tree.c")
            target_include_directories(flashvm_paired_input_route_provider PRIVATE "${paired_media}")
            target_link_libraries(flashvm_paired_input_route_provider PRIVATE flashvm_styxrpc)
            set_property(TARGET flashvm_paired_input_route_provider PROPERTY C_STANDARD 99)
            set(FVM_DVM_INPUT_RUNTIME "" CACHE FILEPATH "DisVM built with the native terminal launch SDK for paired input tests")
            set(FVM_DVM_INPUT_LIMBO "" CACHE FILEPATH "Limbo compiler for paired input tests")
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND FVM_ENABLE_FONTS AND NOT CMAKE_CROSSCOMPILING
                AND FVM_DVM_INPUT_RUNTIME AND FVM_DVM_INPUT_LIMBO)
                find_package(PythonInterp 3 REQUIRED)
                include("${PROJECT_SOURCE_DIR}/../tools/native-as3/External.cmake")
                fvm_native_as3_host(input_compiler input_compiler_target)
                if(input_compiler_target)
                    add_dependencies(flashvm_paired_avm2_input_provider ${input_compiler_target})
                endif()
                set(input_test_args "${PROJECT_SOURCE_DIR}/tests/styxrpc/paired_avm2_input.py"
                    --player $<TARGET_FILE:flashvm_styx_player> --provider $<TARGET_FILE:flashvm_paired_avm2_input_provider>
                    --runtime "${FVM_DVM_INPUT_RUNTIME}" --limbo "${FVM_DVM_INPUT_LIMBO}"
                    --module "${PROJECT_SOURCE_DIR}/../disVM/upstream/module" --compiler "${input_compiler}")
                add_test(NAME flashvm_paired_avm2_input_interpreter COMMAND "${PYTHON_EXECUTABLE}" ${input_test_args})
                set_tests_properties(flashvm_paired_avm2_input_interpreter PROPERTIES TIMEOUT 50)
                # EN: Check all seven nonempty sets against the same external input stream.
                # RU: Сверить все семь непустых наборов на одном внешнем потоке ввода.
                foreach(kinds keyboard mouse touch mouse,keyboard touch,keyboard mouse,touch touch,mouse,keyboard)
                    string(REPLACE "," "_" label "${kinds}")
                    set(test_base "flashvm_paired_avm2_input_${label}")
                    add_test(NAME ${test_base}_interpreter COMMAND "${PYTHON_EXECUTABLE}" ${input_test_args} --kinds ${kinds})
                    set_tests_properties(${test_base}_interpreter PROPERTIES TIMEOUT 50)
                    if(FVM_ENABLE_JIT)
                        add_test(NAME ${test_base}_jit COMMAND "${PYTHON_EXECUTABLE}" ${input_test_args} --kinds ${kinds} --jit)
                        set_tests_properties(${test_base}_jit PROPERTIES TIMEOUT 50)
                    endif()
                endforeach()
                set(route_test_args "${PROJECT_SOURCE_DIR}/tests/styxrpc/paired_input_route.py"
                    --player $<TARGET_FILE:flashvm_styx_player> --provider $<TARGET_FILE:flashvm_paired_input_route_provider>
                    --runtime "${FVM_DVM_INPUT_RUNTIME}" --limbo "${FVM_DVM_INPUT_LIMBO}"
                    --module "${PROJECT_SOURCE_DIR}/../disVM/upstream/module" --compiler "${input_compiler}")
                if(input_compiler_target)
                    add_dependencies(flashvm_paired_input_route_provider ${input_compiler_target})
                endif()
                add_test(NAME flashvm_paired_input_route_interpreter COMMAND "${PYTHON_EXECUTABLE}" ${route_test_args})
                set_tests_properties(flashvm_paired_input_route_interpreter PROPERTIES TIMEOUT 50)
                add_test(NAME flashvm_paired_input_route_interpreter_filter COMMAND "${PYTHON_EXECUTABLE}" ${route_test_args} --refilter)
                set_tests_properties(flashvm_paired_input_route_interpreter_filter PROPERTIES TIMEOUT 50)
                if(FVM_ENABLE_JIT)
                    add_test(NAME flashvm_paired_avm2_input_jit COMMAND "${PYTHON_EXECUTABLE}" ${input_test_args} --jit)
                    set_tests_properties(flashvm_paired_avm2_input_jit PROPERTIES TIMEOUT 50)
                    add_test(NAME flashvm_paired_input_route_jit COMMAND "${PYTHON_EXECUTABLE}" ${route_test_args} --jit)
                    set_tests_properties(flashvm_paired_input_route_jit PROPERTIES TIMEOUT 50)
                    add_test(NAME flashvm_paired_input_route_jit_filter COMMAND "${PYTHON_EXECUTABLE}" ${route_test_args} --refilter --jit)
                    set_tests_properties(flashvm_paired_input_route_jit_filter PROPERTIES TIMEOUT 50)
                endif()
            endif()
            set(FVM_DVM_SDL_INPUT_FIXTURE "" CACHE FILEPATH "Built disvm-input-sdl-test provider (optional real SDL wire test)")
            if(FVM_DVM_SDL_INPUT_FIXTURE)
                add_executable(flashvm_tests_paired_sdl_wire tests/styxrpc/player-sdl-wire.cpp
                    src/styxrpc/player_input.c src/styxrpc/player_input_worker.c src/styxrpc/player_input_delivery.c)
                target_link_libraries(flashvm_tests_paired_sdl_wire PRIVATE flashvm_styxrpc)
                set_target_properties(flashvm_tests_paired_sdl_wire PROPERTIES C_STANDARD 99 CXX_STANDARD 98)
                add_test(NAME flashvm_tests_paired_sdl_wire COMMAND flashvm_tests_paired_sdl_wire "${FVM_DVM_SDL_INPUT_FIXTURE}")
                set_tests_properties(flashvm_tests_paired_sdl_wire PROPERTIES TIMEOUT 25)
            endif()
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
                add_executable(flashvm_tests_paired_crash_watch tests/styxrpc/player-crash-watch.c
                    src/styxrpc/player_crash_watch.c)
                target_link_libraries(flashvm_tests_paired_crash_watch PRIVATE flashvm_styxrpc)
                set_property(TARGET flashvm_tests_paired_crash_watch PROPERTY C_STANDARD 99)
                add_test(NAME flashvm_tests_paired_crash_watch COMMAND flashvm_tests_paired_crash_watch)
                set_tests_properties(flashvm_tests_paired_crash_watch PROPERTIES TIMEOUT 10)
                include(CheckIncludeFile)
                check_include_file(linux/input.h FLASHVM_TEST_HAVE_EVDEV)
                if(FLASHVM_TEST_HAVE_EVDEV)
                    add_executable(flashvm_tests_paired_evdev_wire tests/styxrpc/player-evdev-wire.cpp
                        src/styxrpc/player_input.c src/styxrpc/player_input_worker.c src/styxrpc/player_input_delivery.c
                        "${paired_media}/input_tree.c" "${paired_media}/input_evdev.c"
                        "${paired_media}/input_evdev_map.c" "${paired_media}/input_evdev_keys.c"
                        "${paired_media}/tests/input_evdev_fixture.c")
                    target_include_directories(flashvm_tests_paired_evdev_wire PRIVATE "${paired_media}" "${paired_media}/tests")
                    target_link_libraries(flashvm_tests_paired_evdev_wire PRIVATE flashvm_styxrpc)
                    set_target_properties(flashvm_tests_paired_evdev_wire PROPERTIES C_STANDARD 99 CXX_STANDARD 98)
                    add_test(NAME flashvm_tests_paired_evdev_wire COMMAND flashvm_tests_paired_evdev_wire)
                    set_tests_properties(flashvm_tests_paired_evdev_wire PROPERTIES TIMEOUT 25)
                endif()
            endif()
            add_executable(flashvm_tests_styxrpc_worker_files tests/styxrpc/worker-files.c tests/styxrpc/movie-assets.c)
            target_link_libraries(flashvm_tests_styxrpc_worker_files PRIVATE flashvm_styxrpc Styx::bidir)
            set_property(TARGET flashvm_tests_styxrpc_worker_files PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_styxrpc_worker_files COMMAND flashvm_tests_styxrpc_worker_files)
            set_tests_properties(flashvm_tests_styxrpc_worker_files PROPERTIES TIMEOUT 20)
        endif()
        add_executable(flashvm_tests_styxrpc_named_slots tests/styxrpc/named-slots.c)
        target_link_libraries(flashvm_tests_styxrpc_named_slots PRIVATE flashvm_styxrpc)
        set_property(TARGET flashvm_tests_styxrpc_named_slots PROPERTY C_STANDARD 99)
        add_test(NAME flashvm_tests_styxrpc_named_slots COMMAND flashvm_tests_styxrpc_named_slots)
        target_link_libraries(flashvm_tests_styxrpc_host PRIVATE flashvm_styxrpc Styx::bidir)
        set_property(TARGET flashvm_tests_styxrpc_host PROPERTY C_STANDARD 99)
        if(UNIX AND NOT ANDROID AND TARGET Styx::bidir)
            add_executable(flashvm_tests_styxrpc_node_files tests/styxrpc/node-files.c tests/styxrpc/movie-assets.c)
            target_link_libraries(flashvm_tests_styxrpc_node_files PRIVATE flashvm_styxrpc Styx::bidir)
            set_property(TARGET flashvm_tests_styxrpc_node_files PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_styxrpc_node_files COMMAND flashvm_tests_styxrpc_node_files)
            set_tests_properties(flashvm_tests_styxrpc_node_files PROPERTIES TIMEOUT 10)
            add_executable(flashvm_tests_styxrpc_avm2_movies tests/styxrpc/avm2-movies.c
                tests/styxrpc/avm2-loader-delay.c tests/styxrpc/movie-assets.c)
            target_link_libraries(flashvm_tests_styxrpc_avm2_movies PRIVATE flashvm_styxrpc Styx::bidir)
            set_property(TARGET flashvm_tests_styxrpc_avm2_movies PROPERTY C_STANDARD 99)
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TARGET styxrpc AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
                fvm_check_styx_loader_wrap()
                if(FVM_STYX_LOADER_WRAP)
                    target_sources(flashvm_tests_styxrpc_avm2_movies PRIVATE tests/styxrpc/avm2-loader-iounit.c)
                    target_compile_definitions(flashvm_tests_styxrpc_avm2_movies PRIVATE FVM_TEST_LOADER_OPEN_UNIT)
                    set_property(TARGET flashvm_tests_styxrpc_avm2_movies
                        APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--wrap=convS2M")
                endif()
            endif()
            add_test(NAME flashvm_tests_styxrpc_avm2_movies COMMAND flashvm_tests_styxrpc_avm2_movies
                ${FVM_DOCUMENT_FIXTURES}/DomainMain.swf
                ${FVM_DOCUMENT_FIXTURES}/DomainSeparate.swf
                ${FVM_DOCUMENT_FIXTURES}/LoadMain.swf
                ${FVM_DOCUMENT_FIXTURES}/LoadChild.swf
                ${FVM_DOCUMENT_FIXTURES}/Main.swf)
            if(TARGET fvm_document_movies)
                add_dependencies(flashvm_tests_styxrpc_avm2_movies fvm_document_movies)
            else()
                set_tests_properties(flashvm_tests_styxrpc_avm2_movies PROPERTIES DISABLED TRUE)
            endif()

            set_tests_properties(flashvm_tests_styxrpc_avm2_movies PROPERTIES TIMEOUT 30)
            if(FVM_SWF9_FIXTURES AND EXISTS "${FVM_SWF9_FIXTURES}/URLStreamStyx-false.swf")
                add_executable(flashvm_tests_styxrpc_avm2_url_stream tests/styxrpc/avm2-url-stream.c
                    tests/styxrpc/movie-assets.c)
                target_link_libraries(flashvm_tests_styxrpc_avm2_url_stream PRIVATE flashvm_styxrpc Styx::bidir)
                set_property(TARGET flashvm_tests_styxrpc_avm2_url_stream PROPERTY C_STANDARD 99)
                add_test(NAME flashvm_tests_styxrpc_avm2_url_stream COMMAND flashvm_tests_styxrpc_avm2_url_stream
                    "${FVM_SWF9_FIXTURES}/URLStreamStyx-false.swf")
                set_tests_properties(flashvm_tests_styxrpc_avm2_url_stream PROPERTIES TIMEOUT 30)
            endif()
            add_executable(flashvm_tests_styxrpc_variable_ref tests/styxrpc/variable-ref.c tests/styxrpc/named-ref.cpp)
            target_link_libraries(flashvm_tests_styxrpc_variable_ref PRIVATE flashvm_styxrpc Styx::bidir)
            set_property(TARGET flashvm_tests_styxrpc_variable_ref PROPERTY C_STANDARD 99)
            add_test(NAME flashvm_tests_styxrpc_variable_ref COMMAND flashvm_tests_styxrpc_variable_ref)
            set_tests_properties(flashvm_tests_styxrpc_variable_ref PROPERTIES TIMEOUT 10)
        endif()
    endif()
endif()
