# Copyright (c) 2026 bhgv
# EN: Register VM test/example executables with explicit SDK exclusions.
# RU: Регистрация VM-тестов и примеров с явными исключениями для SDK.

# EN: Reuse the optional, pinned ASC checkout also used by the desktop chooser.
# RU: Использовать необязательную закреплённую копию ASC, как и SWF-диалог.
set(FVM_RUFFLE_ASC_ROOT "" CACHE PATH "Existing pinned ASC checkout (optional offline SDK)")
find_program(FVM_TEST_FFMPEG ffmpeg) # EN: Fixture encoder only. RU: Только кодировщик теста.
include(cmake/tests/ZwsMarkerless.cmake)

# EN: Register one source as a linked program, excluding unavailable SDK profiles.
# RU: Зарегистрировать source как программу, исключая недоступные SDK-профили.
function(fvm_add_program source)
    file(RELATIVE_PATH relative ${PROJECT_SOURCE_DIR} ${source})
    if(relative STREQUAL "examples/embedding/media_parts/main.c" OR relative STREQUAL "examples/embedding/srecords/main.c" OR relative STREQUAL "examples/embedding/resource_events/main.c" OR relative STREQUAL "examples/embedding/hybrid_heartbeat/main.c" OR relative STREQUAL "examples/embedding/resource_files/main.c" OR relative STREQUAL "examples/embedding/resource_9p/main.c")
        return() # The protocol tutorial deliberately links only the standalone C codec.
    endif()
    if(relative STREQUAL "tests/styxrpc_host.c")
        return() # The bridge host is driven by the separate DisVM integration tests.
    endif()
    if(relative MATCHES "^tests/actionscript_(extensions|mutex)\\.cpp$" AND NOT FVM_HAS_LOCAL_STYX_CHANNELS)
        return() # Full script worker scenarios require the native Styx service.
    endif()
    if(relative STREQUAL "tests/avm2_styx_channels.cpp" AND NOT FVM_HAS_LOCAL_STYX_CHANNELS)
        return() # The AVM2 channel fixture uses the existing local StyxRPC service.
    endif()
    if(relative STREQUAL "tests/windows_sapi_mask.cpp" AND NOT WIN32)
        return() # This contract requires actual target Windows SDK declarations.
    endif()
    if(relative MATCHES "^examples/player/(frame_parts|frame_capture|playback_mailbox|playback_control|image_loading|unload_loading|redirect_loading|monitored_loading|async_loading|background_loading|configured_host|embedded_movie|loading|socket_loading)/main.c$")
        return() # Requires the optional player's generated metadata and SDL SDK.
    endif()
    if(relative MATCHES "^examples/frontends/(sdl|sdl3_gpu|clutter3d|gtk3|qt5|linux_fb)/")
        return() # SDK-specific tutorial targets are registered by examples/frontends/CMakeLists.txt.
    endif()
    if(relative MATCHES "font_libraries" AND NOT FVM_ENABLE_FONTS)
        return()
    endif()
    if(relative MATCHES "image_codecs" AND NOT FVM_ENABLE_IMAGE_CODECS)
        return()
    endif()
    if(relative MATCHES "sqlite" AND NOT FVM_ENABLE_SQLITE)
        return()
    endif()
    if(relative MATCHES "(os_ports|avm2_output_progress)" AND NOT FVM_ENABLE_OS_PORTS)
        return()
    endif()
    if(relative MATCHES "(render_jobs|parallel_render)" AND NOT FVM_ENABLE_RENDER_JOBS)
        return()
    endif()
    string(REGEX REPLACE "\\.[^.]+$" "" name ${relative})
    string(REPLACE "/" "_" name ${name})
    set(target flashvm_${name})
    add_executable(${target} ${source})
    if(relative STREQUAL "examples/embedding/native_module/main.c")
        target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/examples/embedding/native_module/module.c")
        set_property(TARGET ${target} PROPERTY C_STANDARD 90)
    endif()
    if(relative STREQUAL "examples/embedding/movie_raster_poll/main.c" OR
       relative STREQUAL "examples/embedding/avm2_api_profile/main.c" OR
       relative STREQUAL "examples/embedding/touch_input/main.c" OR
       relative STREQUAL "examples/embedding/host_gestures/main.c" OR
       relative STREQUAL "examples/embedding/stage_video/main.c" OR
       relative STREQUAL "examples/embedding/enhanced_microphone/main.c")
        set_target_properties(${target} PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    endif()
    target_include_directories(${target} PRIVATE ${PROJECT_SOURCE_DIR}/ports)
    target_link_libraries(${target} PRIVATE flashvm)
    if(TARGET fvm_test_fonts)
        add_dependencies(${target} fvm_test_fonts)
    endif()
    if(target MATCHES "^flashvm_tests_avm2_(async|worker_values)$" AND FVM_HAS_LOCAL_STYX_CHANNELS)
        target_compile_definitions(${target} PRIVATE FVM_TEST_ASYNC_STYX)
    endif()
    # Keep assertions active in test/example executables, including Release.
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
    if(target STREQUAL "flashvm_tests_jit_macos_arm64_native" AND
          CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -fno-omit-frame-pointer)
    endif()
    if(FVM_BUILD_TESTS)
        if(target STREQUAL "flashvm_examples_player_muted_stream_main")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_PLAYER_FIXTURES}/muted_stream/muted-stream.swf)
        elseif(target STREQUAL "flashvm_examples_embedding_movie_raster_poll_main" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            # EN: Compile the movie twice in temporary directories, using the existing source runner.
            # RU: Собрать фильм дважды во временных каталогах существующим раннером исходников.
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/embedding/movie_raster_poll/RasterShaderPollMovie.as")
        elseif(target STREQUAL "flashvm_tests_avm2_output_progress" AND FVM_RUFFLE_ASC_ROOT AND
               FVM_ENABLE_OS_PORTS AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf13/run_output_progress.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf13_output_progress/OutputProgressMovie.as")
        elseif((target STREQUAL "flashvm_tests_avm2_stage3d" OR
                target STREQUAL "flashvm_tests_avm2_remove_children" OR
                target STREQUAL "flashvm_tests_avm2_net_stream_dispose" OR
                target STREQUAL "flashvm_tests_avm2_gc_hint" OR
                target STREQUAL "flashvm_tests_avm2_timeline_paths") AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            if(target STREQUAL "flashvm_tests_avm2_stage3d")
                set(asc_document "swf13_stage3d/Stage3DMovie.as")
            elseif(target STREQUAL "flashvm_tests_avm2_remove_children")
                set(asc_document "swf13_remove_children/RemoveChildrenMovie.as")
            elseif(target STREQUAL "flashvm_tests_avm2_net_stream_dispose")
                set(asc_document "swf13_net_stream_dispose/NetStreamDisposeMovie.as")
            elseif(target STREQUAL "flashvm_tests_avm2_gc_hint")
                set(asc_document "swf13_gc_hint/GCHintMovie.as")
            else()
                set(asc_document "swf13_timeline_paths/TimelinePathMovie.as")
            endif()
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --swf-version 13
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/${asc_document}")
        elseif(target STREQUAL "flashvm_tests_avm2_zws" AND FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            if(TARGET fvm_test_zws_markerless)
                add_dependencies(${target} fvm_test_zws_markerless)
            endif()
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf13/run_zws.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    ${FVM_ZWS_MARKERLESS_ARGS}
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf13_zws/ZwsMovie.as")
        elseif(target STREQUAL "flashvm_tests_flv_avc_playback" AND
               FVM_TEST_FFMPEG AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            set(avc_mode NO_MEDIA)
            if(FVM_ENABLE_MEDIA)
                set(avc_mode MEDIA)
            endif()
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avc/run_generated.py"
                    --ffmpeg "${FVM_TEST_FFMPEG}" --mode "${avc_mode}"
                    --runner "$<TARGET_FILE:${target}>")
            set_tests_properties(${target} PROPERTIES TIMEOUT 120)
        elseif(target STREQUAL "flashvm_tests_avm2_avc_playback" AND
               FVM_ENABLE_MEDIA AND FVM_ENABLE_JIT AND (FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO) AND
               FVM_RUFFLE_ASC_ROOT AND FVM_TEST_FFMPEG AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avc/run_generated.py"
                    --ffmpeg "${FVM_TEST_FFMPEG}" --mode MEDIA
                    --runner "$<TARGET_FILE:${target}>" --asc "${FVM_RUFFLE_ASC_ROOT}"
                    --source "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_avc_playback/AVCPlaybackMovie.as")
            set_tests_properties(${target} PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_touch" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_touch/TouchMovie.as")
            add_test(NAME ${target}_swf9
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 9
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_touch/TouchMovie.as")
            set_tests_properties(${target}_swf9 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_multitouch" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_multitouch/MultitouchMovie.as")
            add_test(NAME ${target}_swf9
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 9
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_multitouch/MultitouchMovie.as")
            set_tests_properties(${target}_swf9 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_gesture_events" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_gesture_events/GestureMovie.as")
            add_test(NAME ${target}_swf9
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 9
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_gesture_events/GestureMovie.as")
            set_tests_properties(${target}_swf9 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_host_gestures" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_host_gestures/HostGestureMovie.as")
            add_test(NAME ${target}_swf9
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 9
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_host_gestures/HostGestureMovie.as")
            set_tests_properties(${target}_swf9 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_string_vectors" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_string_vectors/StringVectorMovie.as")
            add_test(NAME ${target}_swf9
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 9
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_string_vectors/StringVectorMovie.as")
            set_tests_properties(${target}_swf9 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_cursor" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_cursor.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --source "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_mouse_cursor/CursorMovie.as")
        elseif(target STREQUAL "flashvm_tests_avm2_stage_video_events" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 11
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_events/StageVideoEventsMovie.as")
            add_test(NAME ${target}_swf10
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_events/StageVideoEventsMovie.as")
            add_test(NAME ${target}_swf12
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 12
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_events/StageVideoEventsMovie.as")
            set_tests_properties(${target}_swf10 ${target}_swf12 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_stage_render" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_stage_render.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}")
            set_tests_properties(${target} PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_microphone_enhanced" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_cursor.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --source "${PROJECT_SOURCE_DIR}/examples/actionscript/swf12_enhanced_microphone/EnhancedMicrophoneMovie.as")
        elseif(target STREQUAL "flashvm_tests_avm2_stage_video_objects" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 11
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as")
            add_test(NAME ${target}_swf10
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
                    --expect-unsupported "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as")
            add_test(NAME ${target}_swf12
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 12
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as")
            set_tests_properties(${target}_swf10 ${target}_swf12 PROPERTIES TIMEOUT 300)
        elseif(target STREQUAL "flashvm_tests_avm2_cursor_auto" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 11
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_mouse_cursor/AutoCursorMovie.as")
            if(FVM_ENABLE_FONTS)
                add_test(NAME ${target}_text
                    COMMAND "${PYTHON_EXECUTABLE}"
                        "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                        --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 11
                        "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_mouse_cursor/AutoCursorTextMovie.as")
                set_tests_properties(${target}_text PROPERTIES TIMEOUT 300)
            endif()
        elseif(target STREQUAL "flashvm_tests_avm2_cursor_data" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_cursor.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --source "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_mouse_cursor_data/CursorDataMovie.as")
        elseif(target STREQUAL "flashvm_tests_avm2_api_profiles" AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_api_profile.py"
                    --runner "$<TARGET_FILE:${target}>"
                    --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --reflect "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_api_profile/ProfileReflectionMovie.as")
        elseif(target STREQUAL "flashvm_tests_avm2_document_class")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/Main.swf
                ${FVM_DOCUMENT_FIXTURES}/Fails.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_movie_domains")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/DomainMain.swf
                ${FVM_DOCUMENT_FIXTURES}/DomainSeparate.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_linked_symbols")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/SymbolMovie.swf
                ${FVM_DOCUMENT_FIXTURES}/SymbolMovieSeparate.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_loader")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/LoadMain.swf
                ${FVM_DOCUMENT_FIXTURES}/LoadChild.swf
                ${FVM_DOCUMENT_FIXTURES}/Main.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_exceptions")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/ExceptionsMovie.swf
                ${FVM_DOCUMENT_FIXTURES}/ExceptionsSeparate.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_interfaces")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/InterfaceMovie.swf
                ${FVM_DOCUMENT_FIXTURES}/InterfaceSeparate.swf)
        elseif(target STREQUAL "flashvm_tests_avm2_inheritance")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_DOCUMENT_FIXTURES}/InheritedMovie.swf
                ${FVM_DOCUMENT_FIXTURES}/InheritedSeparate.swf)
        else()
            add_test(NAME ${target} COMMAND ${target})
        endif()
        if(target MATCHES "^flashvm_tests_avm2_(document_class|movie_domains|linked_symbols|loader|exceptions|interfaces|inheritance)$")
            if(TARGET fvm_document_movies)
                add_dependencies(${target} fvm_document_movies)
            else()
                set_tests_properties(${target} PROPERTIES DISABLED TRUE)
            endif()
        elseif(target STREQUAL "flashvm_examples_player_muted_stream_main")
            add_dependencies(${target} fvm_player_movies)
        endif()
        set_tests_properties(${target} PROPERTIES TIMEOUT 30)
        if(target STREQUAL "flashvm_tests_avm2_bitmaps" OR
              target STREQUAL "flashvm_tests_avm2_timers" OR
              target STREQUAL "flashvm_tests_avm2_text" OR
              target STREQUAL "flashvm_tests_avm2_sprite_drag" OR
              target STREQUAL "flashvm_tests_avm2_scene3d_input" OR
              target STREQUAL "flashvm_tests_avm2_scene3d_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_path_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_triangles_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_data_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_bitmap_data_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_gradient_data_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_stroke_data_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_projective_mesh_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_projective_paint_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_projective_stroke_render" OR
              target STREQUAL "flashvm_tests_avm2_graphics_options_admission" OR
              target STREQUAL "flashvm_tests_avm2_stage_render" OR
              target STREQUAL "flashvm_tests_avm2_xml" OR
              target STREQUAL "flashvm_tests_avm2_tab_image" OR
              target STREQUAL "flashvm_tests_avm2_focus_same_tab" OR
              target STREQUAL "flashvm_tests_avm2_loader_bytes" OR
              target STREQUAL "flashvm_tests_avm2_loader_stream" OR
              target STREQUAL "flashvm_tests_avm2_touch" OR
              target STREQUAL "flashvm_tests_avm2_multitouch" OR
              target STREQUAL "flashvm_tests_avm2_gesture_events" OR
              target STREQUAL "flashvm_tests_avm2_host_gestures" OR
              target STREQUAL "flashvm_tests_flv_avc_playback" OR
              target STREQUAL "flashvm_tests_avm2_avc_playback" OR
              target STREQUAL "flashvm_tests_avm2_string_vectors" OR
              target STREQUAL "flashvm_tests_avm2_cursor" OR
              target STREQUAL "flashvm_tests_avm2_microphone_enhanced" OR
              target STREQUAL "flashvm_tests_avm2_stage_video_objects" OR
              target STREQUAL "flashvm_tests_avm2_stage_video_events" OR
              target STREQUAL "flashvm_tests_avm2_cursor_auto" OR
              target STREQUAL "flashvm_tests_avm2_cursor_data" OR
              target STREQUAL "flashvm_tests_avm2_api_profiles" OR
              target STREQUAL "flashvm_tests_avm2_worker_domains" OR
              target STREQUAL "flashvm_tests_avm2_desktop_toolbar" OR
              target STREQUAL "flashvm_tests_avm2_native_document" OR
              target STREQUAL "flashvm_tests_avm2_source_debug" OR
              target STREQUAL "flashvm_tests_avm2_scalar_build" OR
              target STREQUAL "flashvm_tests_avm2_socket_os_ports" OR
              target STREQUAL "flashvm_tests_avm2_output_progress" OR
              target STREQUAL "flashvm_tests_avm2_zws" OR
              target STREQUAL "flashvm_tests_avm2_remove_children" OR
            target STREQUAL "flashvm_tests_avm2_stage3d" OR
              target STREQUAL "flashvm_tests_avm2_net_stream_dispose" OR
              target STREQUAL "flashvm_tests_avm2_gc_hint" OR
              target STREQUAL "flashvm_tests_avm2_timeline_paths" OR
              target STREQUAL "flashvm_tests_avm2_player9_host" OR
              target STREQUAL "flashvm_tests_avm2_sound_extract" OR
              target STREQUAL "flashvm_tests_avm2_sound_dynamic" OR
              target STREQUAL "flashvm_tests_avm2_file_save" OR
              target STREQUAL "flashvm_examples_embedding_graphics_mesh_draw_main" OR
              target STREQUAL "flashvm_examples_embedding_graphics_mesh_record_main" OR
              target STREQUAL "flashvm_examples_embedding_pbj_shader_layer_main" OR
              target STREQUAL "flashvm_examples_embedding_movie_raster_poll_main" OR
              target STREQUAL "flashvm_tests_display_shader_work_poll" OR
              target STREQUAL "flashvm_examples_frontends_headless_main" OR
              target STREQUAL "flashvm_tests_avm1_local_connection_ipc" OR
              target STREQUAL "flashvm_tests_jit_macos_native" OR
              target STREQUAL "flashvm_tests_jit_windows_unwind" OR
              target STREQUAL "flashvm_tests_jit_macos_arm64_port" OR
              target STREQUAL "flashvm_tests_jit_macos_arm64_native" OR
              target STREQUAL "flashvm_tests_jit_native_instances")
            # Missing source-built movies, host capabilities or JIT backends skip explicitly.
            set_tests_properties(${target} PROPERTIES SKIP_RETURN_CODE 77)
        endif()
        if((target STREQUAL "flashvm_examples_embedding_movie_raster_poll_main" OR
            target STREQUAL "flashvm_tests_avm2_output_progress" OR
            target STREQUAL "flashvm_tests_avm2_zws" OR
            target STREQUAL "flashvm_tests_avm2_remove_children" OR
            target STREQUAL "flashvm_tests_avm2_stage3d" OR
            target STREQUAL "flashvm_tests_avm2_net_stream_dispose" OR
            target STREQUAL "flashvm_tests_avm2_gc_hint" OR
            target STREQUAL "flashvm_tests_avm2_timeline_paths" OR
            target STREQUAL "flashvm_tests_avm2_cursor" OR
              target STREQUAL "flashvm_tests_avm2_microphone_enhanced" OR
              target STREQUAL "flashvm_tests_avm2_stage_video_objects" OR
              target STREQUAL "flashvm_tests_avm2_stage_video_events" OR
              target STREQUAL "flashvm_tests_avm2_cursor_auto" OR
              target STREQUAL "flashvm_tests_avm2_cursor_data" OR
            target STREQUAL "flashvm_tests_avm2_api_profiles" OR
            target STREQUAL "flashvm_tests_avm2_touch" OR
            target STREQUAL "flashvm_tests_avm2_multitouch" OR
            target STREQUAL "flashvm_tests_avm2_gesture_events" OR
            target STREQUAL "flashvm_tests_avm2_host_gestures" OR
            target STREQUAL "flashvm_tests_avm2_string_vectors") AND
           FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            # EN: The optional source compile has longer independent ASC timeouts.
            # RU: Необязательная сборка из исходников использует более долгие лимиты ASC.
            set_tests_properties(${target} PROPERTIES TIMEOUT 300)
        endif()
        if(target STREQUAL "flashvm_tests_avm1_clone_sprite_allocation" OR
              target STREQUAL "flashvm_tests_color_matrix_filter_allocation" OR
              target STREQUAL "flashvm_tests_convolution_filter_allocation" OR
              target STREQUAL "flashvm_tests_property_version_exhaustive" OR
              target STREQUAL "flashvm_tests_property_version_exhaustive_execution")
            # Exhaustive graph/attribute/allocation matrices run longer under ASan/UBSan.
            set_tests_properties(${target} PROPERTIES TIMEOUT 180)
        endif()
    endif()
endfunction()
if(FVM_BUILD_TESTS)
    file(GLOB FVM_TEST_SOURCES tests/*.c tests/*.cpp)
    foreach(source ${FVM_TEST_SOURCES})
        fvm_add_program(${source})
    endforeach()
elseif(FVM_BUILD_DESKTOP_FRONTEND AND (FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO))
    # EN/RU: Keep the installed-player replay available on demand / тест для установленного плеера по запросу.
    fvm_add_program("${PROJECT_SOURCE_DIR}/tests/movie_preview_layers.cpp")
    set_target_properties(flashvm_tests_movie_preview_layers PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()
if(FVM_BUILD_EXAMPLES)
    file(GLOB_RECURSE FVM_EXAMPLE_SOURCES examples/*/main.c examples/*/main.cpp)
    foreach(source ${FVM_EXAMPLE_SOURCES})
        fvm_add_program(${source})
    endforeach()
endif()

# EN: Compile the font-registered bidi SWF from source and test both engines.
# RU: Собрать bidi SWF со шрифтом из исходников и проверить оба движка.
if(FVM_BUILD_TESTS AND FVM_ENABLE_FONTS AND FVM_ENABLE_JIT AND
   FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
    find_package(PythonInterp 3 REQUIRED)
    add_test(NAME flashvm_fte_bidi_source
        COMMAND "${PYTHON_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
            --runner "$<TARGET_FILE:flashvm_tests_avm2_font_metrics_device>"
            --ruffle "${FVM_RUFFLE_ASC_ROOT}" --swf-version 10
            "${PROJECT_SOURCE_DIR}/examples/actionscript/swf10_font_metrics/BidiMovie.as")
    set_tests_properties(flashvm_fte_bidi_source PROPERTIES TIMEOUT 300)
endif()

if(FVM_BUILD_EXAMPLES OR FVM_EXAMPLE_SDL3_GPU OR FVM_EXAMPLE_CLUTTER3D OR FVM_EXAMPLE_LINUX_FB)
    add_subdirectory(examples/frontends)
endif()
