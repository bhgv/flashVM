# Copyright (c) 2026 bhgv
# EN: Register VM test/example executables with explicit SDK exclusions.
# RU: Регистрация VM-тестов и примеров с явными исключениями для SDK.

# EN: Optional pinned ASC checkout for the remaining legacy source fixtures.
# RU: Необязательная закреплённая копия ASC для оставшихся старых исходных тестов.
set(FVM_RUFFLE_ASC_ROOT "" CACHE PATH "Existing pinned ASC checkout (optional offline SDK)")
set(FVM_PVRTC_SDK_DIR "" CACHE PATH "Optional offline PowerVR reference containing PVRTDecompress.cpp and .h")
find_program(FVM_TEST_FFMPEG ffmpeg) # EN: Fixture encoder only. RU: Только кодировщик теста.
include(cmake/tests/NativeAs3.cmake)
include(cmake/tests/LeaseButton.cmake)
include(cmake/tests/ZwsMarkerless.cmake)

# EN: Register one source as a linked program, excluding unavailable SDK profiles.
# RU: Зарегистрировать source как программу, исключая недоступные SDK-профили.
function(fvm_add_program source)
    file(RELATIVE_PATH relative ${PROJECT_SOURCE_DIR} ${source})
    # EN: Keep the independent SDK oracle outside normal C++98 builds.
    # RU: Внешняя проверка SDK не нужна для обычной сборки C++98.
    if(relative STREQUAL "tests/graphics_atf_pvrtc_oracle.cpp" AND NOT FVM_PVRTC_SDK_DIR)
        return()
    endif()
    if(relative STREQUAL "examples/embedding/media_parts/main.c" OR relative STREQUAL "examples/embedding/srecords/main.c" OR relative STREQUAL "examples/embedding/resource_events/main.c" OR relative STREQUAL "examples/embedding/hybrid_heartbeat/main.c" OR relative STREQUAL "examples/embedding/resource_files/main.c" OR relative STREQUAL "examples/embedding/resource_9p/main.c")
        return() # The protocol tutorial deliberately links only the standalone C codec.
    endif()
    if(relative STREQUAL "examples/embedding/lease_button/main.c")
        return() # The native AS3 tutorial has its own source-built targets.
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
    if(relative MATCHES "^tests/graphics_gles_" AND NOT FVM_STAGE3D_GL_AVAILABLE)
        return()
    endif()
    if(relative STREQUAL "tests/avm2_stage3d_models.cpp")
        set(ide_models "${PROJECT_SOURCE_DIR}/../flashVM/tests/fixtures/stage3d-models")
        if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT IS_DIRECTORY "${ide_models}")
            return() # Standalone FlashVM sources can be built without the desktop tree.
        endif()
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
    if(relative STREQUAL "tests/graphics_atf_pvrtc_oracle.cpp")
        target_sources(${target} PRIVATE "${FVM_PVRTC_SDK_DIR}/PVRTDecompress.cpp")
        target_include_directories(${target} PRIVATE "${FVM_PVRTC_SDK_DIR}")
        set_target_properties(${target} PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES)
    endif()
    if(relative MATCHES "^tests/graphics_gles_")
        target_include_directories(${target} SYSTEM PRIVATE "${FVM_GL_HEADERS}")
    endif()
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
        if(FVM_TEST_NATIVE_AS3 AND target STREQUAL "flashvm_tests_avm2_timeline")
            fvm_add_bitmap_threshold_tests(${target})
        endif()
        if(target STREQUAL "flashvm_examples_player_muted_stream_main")
            add_test(NAME ${target} COMMAND ${target}
                ${FVM_PLAYER_FIXTURES}/muted_stream/muted-stream.swf)
        elseif(FVM_TEST_NATIVE_AS3 AND DEFINED fvm_as3_source_${target})
            fvm_add_native_as3_test(${target} "${fvm_as3_source_${target}}")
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
                target STREQUAL "flashvm_tests_avm2_stage3d_draw" OR
                target STREQUAL "flashvm_tests_avm2_stage3d_multisample" OR
                target STREQUAL "flashvm_tests_avm2_stage3d_atf") AND
               FVM_RUFFLE_ASC_ROOT AND NOT CMAKE_CROSSCOMPILING)
            find_package(PythonInterp 3 REQUIRED)
            if(target STREQUAL "flashvm_tests_avm2_stage3d")
                set(asc_document "swf13_stage3d/Stage3DMovie.as")
            elseif(target STREQUAL "flashvm_tests_avm2_stage3d_draw")
                set(asc_document "swf13_stage3d_draw/Stage3DDrawMovie.as")
            elseif(target STREQUAL "flashvm_tests_avm2_stage3d_atf")
                set(asc_document "swf13_stage3d_atf/Stage3DAtfMovie.as")
            else()
                set(asc_document "swf13_stage3d_multisample/Stage3DMultisampleMovie.as")
            endif()
            add_test(NAME ${target}
                COMMAND "${PYTHON_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf10/run_asc_trace.py"
                    --runner "$<TARGET_FILE:${target}>" --ruffle "${FVM_RUFFLE_ASC_ROOT}"
                    --swf-version 13
                    "${PROJECT_SOURCE_DIR}/examples/actionscript/${asc_document}")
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
        elseif(target STREQUAL "flashvm_tests_avm2_stage3d_models")
            add_test(NAME ${target} COMMAND ${target}
                "${ide_models}/boat.obj.txt" "${ide_models}/beacon.obj.txt")
            add_test(NAME ${target}_software COMMAND ${target}
                "${ide_models}/boat.obj.txt" "${ide_models}/beacon.obj.txt" --software)
            if(FVM_STAGE3D_GL_AVAILABLE)
                add_test(NAME ${target}_gles COMMAND ${target}
                    "${ide_models}/boat.obj.txt" "${ide_models}/beacon.obj.txt" --gles)
                set_tests_properties(${target}_gles PROPERTIES SKIP_RETURN_CODE 77)
            endif()
        elseif(relative MATCHES "^tests/graphics_gles_")
            add_test(NAME ${target} COMMAND ${target})
            set_tests_properties(${target} PROPERTIES SKIP_RETURN_CODE 77)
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
        include("${PROJECT_SOURCE_DIR}/cmake/tests/ProgramProperties.cmake")
    endif()
endfunction()
if(FVM_BUILD_TESTS)
    file(GLOB FVM_TEST_SOURCES tests/*.c tests/*.cpp)
    foreach(source ${FVM_TEST_SOURCES})
        fvm_add_program(${source})
    endforeach()
    # EN: Trusted test DSO independent of the VM link, loaded only by its test host.
    # RU: Доверенная тестовая библиотека без линковки с VM, только для тестового хоста.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_library(fvm_native_unload_fixture MODULE tests/native_unload/module.c)
        target_include_directories(fvm_native_unload_fixture PRIVATE "${PROJECT_SOURCE_DIR}/include")
        set_target_properties(fvm_native_unload_fixture PROPERTIES C_VISIBILITY_PRESET default)
        add_executable(flashvm_tests_native_unload tests/native_unload/host.c tests/native_unload/workers.c)
        target_link_libraries(flashvm_tests_native_unload PRIVATE flashvm ${CMAKE_DL_LIBS})
        add_dependencies(flashvm_tests_native_unload fvm_native_unload_fixture)
        add_test(NAME flashvm_tests_native_unload
            COMMAND flashvm_tests_native_unload "$<TARGET_FILE:fvm_native_unload_fixture>")
        set_tests_properties(flashvm_tests_native_unload PROPERTIES TIMEOUT 60)
        # EN: Check the reusable host loader with independent valid and incompatible DSOs.
        # RU: Проверить загрузчик хоста с независимыми совместимым и несовместимым DSO.
        add_library(fvm_native_module_fixture MODULE tests/native_module/module.c)
        add_library(fvm_native_module_wrong_abi MODULE tests/native_module/module.c)
        foreach(module fvm_native_module_fixture fvm_native_module_wrong_abi)
            target_include_directories(${module} PRIVATE "${PROJECT_SOURCE_DIR}/include")
            set_target_properties(${module} PROPERTIES C_VISIBILITY_PRESET hidden)
        endforeach()
        target_compile_definitions(fvm_native_module_wrong_abi PRIVATE FVM_TEST_WRONG_MODULE_ABI=1)
        # EN: Inspect only a DSO compiled for a known Linux target.
        # RU: Проверить DSO, собранную для известной платформы Linux.
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64|aarch64|arm64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
                set(ane_target Linux-ARM64)
            else()
                set(ane_target Linux-x86-64)
            endif()
            add_dependencies(flashvm_tests_ane_library fvm_native_module_fixture)
            add_test(NAME flashvm_tests_ane_library_dso COMMAND flashvm_tests_ane_library
                "$<TARGET_FILE:fvm_native_module_fixture>" "${ane_target}")
        endif()
        add_executable(flashvm_tests_native_module tests/native_module/host.c)
        target_link_libraries(flashvm_tests_native_module PRIVATE flashvm)
        add_dependencies(flashvm_tests_native_module fvm_native_module_fixture
            fvm_native_module_wrong_abi fvm_native_unload_fixture)
        add_test(NAME flashvm_tests_native_module COMMAND flashvm_tests_native_module
            "$<TARGET_FILE:fvm_native_module_fixture>" "$<TARGET_FILE:fvm_native_module_wrong_abi>"
            "$<TARGET_FILE:fvm_native_unload_fixture>")
        set_tests_properties(flashvm_tests_native_module PROPERTIES TIMEOUT 60)
        # EN: The same no-link library is callable through explicit AVM2 values.
        # RU: Та же независимая библиотека вызывается через явные значения AVM2.
        add_executable(flashvm_tests_native_module_avm2 tests/native_module/avm2.cpp
            tests/native_module/event_callbacks.cpp
            tests/native_module/timer_callbacks.cpp
            tests/native_module/text_callbacks.cpp)
        target_link_libraries(flashvm_tests_native_module_avm2 PRIVATE flashvm)
        add_dependencies(flashvm_tests_native_module_avm2 fvm_native_module_fixture)
        add_test(NAME flashvm_tests_native_module_avm2 COMMAND flashvm_tests_native_module_avm2
            "$<TARGET_FILE:fvm_native_module_fixture>")
        set_tests_properties(flashvm_tests_native_module_avm2 PROPERTIES TIMEOUT 60)
    endif()
    if(FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
       CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        add_test(NAME flashvm_tests_avm2_register_loop_native
                 COMMAND flashvm_tests_avm2_register_loop --require-register-loop)
        add_test(NAME flashvm_tests_avm2_register_number_native
                 COMMAND flashvm_tests_avm2_register_number --require-register-number)
        add_test(NAME flashvm_tests_avm2_register_objects_native
                 COMMAND flashvm_tests_avm2_register_objects --require-register-objects)
        add_test(NAME flashvm_tests_avm2_register_flow_native
                 COMMAND flashvm_tests_avm2_register_flow --require-register-flow)
        add_test(NAME flashvm_tests_avm2_register_regions_native
                 COMMAND flashvm_tests_avm2_register_regions --require-register-regions)
        add_test(NAME flashvm_tests_avm2_register_dictionary_native
                 COMMAND flashvm_tests_avm2_register_dictionary --require-register-dictionary)
        add_test(NAME flashvm_tests_avm2_register_containers_native
                 COMMAND flashvm_tests_avm2_register_containers --require-register-containers)
        # EN: The exhaustive container fixture exceeds 30 s on shared CPUs.
        # RU: Полный тест контейнеров занимает более 30 с на общих CPU.
        set_tests_properties(flashvm_tests_avm2_register_containers
            flashvm_tests_avm2_register_containers_native PROPERTIES TIMEOUT 120)
        add_test(NAME flashvm_tests_avm2_register_strings_native
                 COMMAND flashvm_tests_avm2_register_strings --require-register-strings)
        add_test(NAME flashvm_tests_avm2_register_checkpoints_native
                 COMMAND flashvm_tests_avm2_register_checkpoints --require-register-checkpoints)
    endif()
elseif(FVM_BUILD_DESKTOP_FRONTEND AND (FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO))
    # EN/RU: Keep the installed-player replay available on demand / тест для установленного плеера по запросу.
    fvm_add_program("${PROJECT_SOURCE_DIR}/tests/movie_preview_layers.cpp")
    set_target_properties(flashvm_tests_movie_preview_layers PROPERTIES EXCLUDE_FROM_ALL TRUE)
    fvm_add_program("${PROJECT_SOURCE_DIR}/tests/movie_preview_clock.cpp")
    set_target_properties(flashvm_tests_movie_preview_clock PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()
if(FVM_BUILD_EXAMPLES)
    file(GLOB_RECURSE FVM_EXAMPLE_SOURCES examples/*/main.c examples/*/main.cpp)
    foreach(source ${FVM_EXAMPLE_SOURCES})
        fvm_add_program(${source})
    endforeach()
endif()

# EN/RU: Exact shared catalogue regression needs no ASC checkout.
# Проверка общего каталога не требует ASC.
if(TARGET flashvm_tests_avm2_api_profiles)
    add_test(NAME flashvm_tests_avm2_api_profiles_catalog
        COMMAND flashvm_tests_avm2_api_profiles --catalog)
endif()

# EN: Optional independent format oracle, in addition to the ordinary ABC test.
# RU: Независимая проверка формата дополнительно к обычному тесту ABC.
if(TARGET flashvm_tests_avm2_byte_array_compression AND NOT CMAKE_CROSSCOMPILING)
    find_package(PythonInterp 3 QUIET)
    if(PYTHONINTERP_FOUND)
        execute_process(COMMAND "${PYTHON_EXECUTABLE}" -c "import lzma" RESULT_VARIABLE FVM_PYTHON_LZMA)
        if(FVM_PYTHON_LZMA EQUAL 0)
            add_test(NAME flashvm_tests_avm2_byte_array_compression_oracle
                COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/avm2_byte_array_compression_oracle.py"
                "$<TARGET_FILE:flashvm_tests_avm2_byte_array_compression>")
        endif()
    endif()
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
