# Copyright (c) 2026 bhgv
# EN: Register independent SWF 9 traces and frames and verify the Player 9 catalogue.
# RU: Зарегистрировать независимые трассы и кадры SWF 9 и проверить каталог Player 9.

set(FVM_SWF9_PLAYERGLOBAL "" CACHE FILEPATH "Player 9 playerglobal.swc for native catalogue validation")
set(FVM_SWF9_REFERENCE_FIXTURES "" CACHE PATH "Directory containing the pinned SWF 9 navigation fixtures")
set(FVM_SWF9_SOURCE_REFERENCE_FIXTURES "" CACHE PATH "Pinned reference traces and PNGs with movies rebuilt as SWF 9")
set(FVM_SWF9_MEDIA_REFERENCE_FIXTURES "" CACHE PATH "Pinned video color conversion movies adapted to SWF 9")
# EN: Share the native ABC reader. The static audit needs no Flash runtime or mxmlc.
# RU: Общий декодер ABC. Для статической сверки не нужны Flash Player и mxmlc.
set(FVM_PLAYERGLOBAL_ROOT "" CACHE PATH "Local playerglobal SDKs in 13.0 through 20.0 subdirectories")
set(FVM_PLAYERGLOBAL_LATE_ROOT "" CACHE PATH "Local playerglobal SDKs in 20.0 through 30.0 subdirectories")
if(FVM_BUILD_TESTS AND (FVM_SWF9_PLAYERGLOBAL OR FVM_PLAYERGLOBAL_ROOT OR FVM_PLAYERGLOBAL_LATE_ROOT) AND NOT CMAKE_CROSSCOMPILING)
    add_executable(flashvm_player9_members "${PROJECT_SOURCE_DIR}/tests/reference/player9_members.cpp")
    target_link_libraries(flashvm_player9_members PRIVATE flashvm)
    if(FVM_PLAYERGLOBAL_LATE_ROOT)
        if(NOT Python3_Interpreter_FOUND)
            message(FATAL_ERROR "The FP20-30 SDK audit requires Python 3")
        endif()
        add_test(NAME flashvm_playerglobal_delta_late COMMAND "${Python3_EXECUTABLE}" -B
            "${PROJECT_SOURCE_DIR}/scripts/check_playerglobal_delta.py" --series 20-30
            --root "${FVM_PLAYERGLOBAL_LATE_ROOT}" --members "$<TARGET_FILE:flashvm_player9_members>")
    endif()
    if(FVM_PLAYERGLOBAL_ROOT)
        if(NOT Python3_Interpreter_FOUND)
            message(FATAL_ERROR "The FP13-20 SDK audit requires Python 3")
        endif()
        add_test(NAME flashvm_playerglobal_delta COMMAND "${Python3_EXECUTABLE}" -B
            "${PROJECT_SOURCE_DIR}/scripts/check_playerglobal_delta.py"
            --root "${FVM_PLAYERGLOBAL_ROOT}" --members "$<TARGET_FILE:flashvm_player9_members>")
    endif()
endif()
if(FVM_BUILD_TESTS AND FVM_SWF9_PLAYERGLOBAL AND NOT CMAKE_CROSSCOMPILING)
    if(NOT TARGET flashvm_reference_swf OR NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR "The Player 9 catalogue check requires FVM_BUILD_REFERENCE_RUNNER and Python 3")
    endif()
    find_program(FVM_SWF9_MXMLC NAMES mxmlc mxmlc.exe mxmlc.bat HINTS "$ENV{FLEX_HOME}/bin")
    if(NOT FVM_SWF9_MXMLC)
        message(FATAL_ERROR "Set FLEX_HOME or FVM_SWF9_MXMLC for the Player 9 catalogue check")
    endif()
    add_custom_target(flashvm_swf9_catalogue DEPENDS flashvm_reference_swf flashvm_tests_avm2_scalar_build
        flashvm_player9_members)
    add_test(NAME flashvm_swf9_player9_catalogue COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/scripts/check_swf9_definitions.py"
        --mxmlc "${FVM_SWF9_MXMLC}" --playerglobal "${FVM_SWF9_PLAYERGLOBAL}"
        --runner "$<TARGET_FILE:flashvm_reference_swf>" --playback "$<TARGET_FILE:flashvm_tests_avm2_scalar_build>"
        --members "$<TARGET_FILE:flashvm_player9_members>"
        --matrix "${CMAKE_CURRENT_BINARY_DIR}/player9-members.tsv" --require-all)
    set_tests_properties(flashvm_swf9_player9_catalogue PROPERTIES LABELS swf9-reference TIMEOUT 150)
    if(TARGET flashvm_tests_avm2_timeline)
        add_dependencies(flashvm_swf9_catalogue flashvm_tests_avm2_timeline)
        foreach(optimized IN ITEMS false true)
            add_test(NAME "flashvm_swf9_reference_closure_scope_${optimized}" COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/run_flex_trace.py"
                --mxmlc "${FVM_SWF9_MXMLC}" --playerglobal "${FVM_SWF9_PLAYERGLOBAL}" --optimized "${optimized}"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/demo/Player9ClosureMovie.as"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/demo/Player9ClosureMovie.trace.txt" "$<TARGET_FILE:flashvm_tests_avm2_timeline>")
            set_tests_properties("flashvm_swf9_reference_closure_scope_${optimized}" PROPERTIES LABELS swf9-reference TIMEOUT 65)
        endforeach()
    endif()
    if(TARGET flashvm_swf9_corpus AND TARGET flashvm_tests_avm2_socket_os_ports)
        add_dependencies(flashvm_swf9_corpus flashvm_tests_avm2_socket_os_ports)
        foreach(optimized IN ITEMS false true)
            add_test(NAME "flashvm_swf9_Player9Socket_${optimized}" COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/run_socket_fixture.py"
                --mxmlc "${FVM_SWF9_MXMLC}" --playerglobal "${FVM_SWF9_PLAYERGLOBAL}" --optimized "${optimized}"
                "$<TARGET_FILE:flashvm_tests_avm2_socket_os_ports>")
            set_tests_properties("flashvm_swf9_Player9Socket_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 90)
            add_test(NAME "flashvm_swf9_Player9XMLSocket_${optimized}" COMMAND "${Python3_EXECUTABLE}"
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/run_socket_fixture.py"
                --xml --mxmlc "${FVM_SWF9_MXMLC}" --playerglobal "${FVM_SWF9_PLAYERGLOBAL}" --optimized "${optimized}"
                "$<TARGET_FILE:flashvm_tests_avm2_socket_os_ports>")
            set_tests_properties("flashvm_swf9_Player9XMLSocket_${optimized}" PROPERTIES LABELS swf9-corpus TIMEOUT 90)
        endforeach()
    endif()
endif()

if(FVM_BUILD_TESTS AND FVM_SWF9_SOURCE_REFERENCE_FIXTURES)
    add_custom_target(flashvm_swf9_source_reference DEPENDS flashvm_tests_avm2_timeline)
    set(swf9_source_movies try_catch_typed stage_direct_children focus_stage focus_root_movie
        bitmapdata_rectangle_rounding bitmapdata_colortransform_oob flash_media_video_constructor soundmixer_buffertime)
    foreach(fixture IN ITEMS verify_unreachable_exception getouterscope with scope_optimizations scopes_dont_cache/order-1 scopes_dont_cache/order-2
            class_init_interpreter_mode supercalls_coerce construct_interface constructprop_method
            constructsuper_null constructprop_dynamic_primitive
            getouterscope_two_classobjects supercall_two_classobjects
            class_supercalls_mismatched class_supercalls_errors
            array_enumeration_elements function_call_arguments_enumerate object_enumeration qname_enumeration
            namespace_enumeration_order coerce_return_type_fail coerce_return_void int_instanceof
            super_get_call superinterface_call superinterface_instanceof
            constructors_vs_timeline)
        if(EXISTS "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/${fixture}/Test-v9.swf")
            list(APPEND swf9_source_movies "${fixture}")
        endif()
    endforeach()
    # EN: Check both engines over the fixture's recorded tick count.
    # RU: Проверить оба движка за число тактов, записанное для фильма.
    function(fvm_add_swf9_source_trace fixture ticks)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/${fixture}")
        string(REPLACE "/" "_" test_name "${fixture}")
        add_test(NAME "flashvm_swf9_reference_${test_name}"
            COMMAND flashvm_tests_avm2_timeline --reference "${folder}/Test-v9.swf" "${folder}/output.txt" "${ticks}")
        set_tests_properties("flashvm_swf9_reference_${test_name}"
            PROPERTIES LABELS "swf9-reference;swf9-source-reference" TIMEOUT 30)
    endfunction()
    foreach(fixture IN LISTS swf9_source_movies)
        fvm_add_swf9_source_trace("${fixture}" 1)
    endforeach()
    foreach(fixture IN ITEMS movieclip_next_scene movieclip_prev_scene)
        if(EXISTS "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/${fixture}/Test-v9.swf")
            fvm_add_swf9_source_trace("${fixture}" 5)
        endif()
    endforeach()
    # EN: Run the fixture through both providers, mounting only the listed files.
    # RU: Проверить фильм с двумя поставщиками, подключив только указанные файлы.
    function(fvm_add_swf9_loader_reference fixture)
        if(NOT TARGET flashvm_test_swf9_loader_reference)
            add_executable(flashvm_test_swf9_loader_reference "${PROJECT_SOURCE_DIR}/tests/reference/avm2_loader_reference.cpp")
            target_link_libraries(flashvm_test_swf9_loader_reference PRIVATE flashvm)
            add_dependencies(flashvm_swf9_source_reference flashvm_test_swf9_loader_reference)
        endif()
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/${fixture}")
        foreach(provider IN ITEMS buffer stream)
            add_test(NAME "flashvm_swf9_reference_${fixture}_${provider}"
                COMMAND flashvm_test_swf9_loader_reference "${folder}" "${provider}" ${ARGN})
            set_tests_properties("flashvm_swf9_reference_${fixture}_${provider}"
                PROPERTIES LABELS "swf9-reference;swf9-source-reference" TIMEOUT 30)
        endforeach()
    endfunction()
    if(FVM_ENABLE_IMAGE_CODECS AND EXISTS "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/loader_bitmap_transparency/Test-v9.swf")
        fvm_add_swf9_loader_reference(loader_bitmap_transparency test.jpg test.png test_rgba.png)
    endif()
    if(EXISTS "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/loader_reuse/Test-v9.swf")
        fvm_add_swf9_loader_reference(loader_reuse loaded.swf)
    endif()
    if(FVM_ENABLE_FONTS)
        add_dependencies(flashvm_swf9_source_reference flashvm_tests_avm2_text)
        set(swf9_source_text_movies focus_remove focus_events_code edittext_paragraph_methods)
        if(EXISTS "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/movieclip_super_is_symbol/Test-v9.swf")
            list(APPEND swf9_source_text_movies movieclip_super_is_symbol)
        endif()
        foreach(fixture IN LISTS swf9_source_text_movies)
            set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/${fixture}")
            add_test(NAME "flashvm_swf9_reference_${fixture}"
                COMMAND flashvm_tests_avm2_text --reference "${FVM_TEST_FONT_DIR}/geometry.ttf"
                    "${folder}/Test-v9.swf" "${folder}/output.txt")
            set_tests_properties("flashvm_swf9_reference_${fixture}"
                PROPERTIES LABELS "swf9-reference;swf9-source-reference" TIMEOUT 30)
        endforeach()
    endif()
    if(FVM_ENABLE_IMAGE_CODECS AND (FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO))
        add_executable(flashvm_test_avm2_pixels "${PROJECT_SOURCE_DIR}/tests/reference/avm2_pixels.cpp")
        target_link_libraries(flashvm_test_avm2_pixels PRIVATE flashvm)
        add_dependencies(flashvm_swf9_source_reference flashvm_test_avm2_pixels)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_draw_colortransform")
        add_test(NAME flashvm_swf9_reference_bitmapdata_draw_colortransform
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 1)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_draw_alpha_erase")
        add_test(NAME flashvm_swf9_reference_bitmapdata_draw_alpha_erase
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        add_test(NAME flashvm_swf9_reference_bitmapdata_draw_alpha_erase_trace
            COMMAND flashvm_tests_avm2_timeline --reference "${folder}/Test-v9.swf" "${folder}/output.txt" 1)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/stage_direct_children")
        add_test(NAME flashvm_swf9_reference_stage_mask
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_color_matrix_clip")
        add_test(NAME flashvm_swf9_reference_bitmapdata_color_matrix_clip
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_clone_transparency")
        add_test(NAME flashvm_swf9_reference_bitmapdata_clone_transparency
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_copychannel_clip")
        add_test(NAME flashvm_swf9_reference_bitmapdata_copychannel_clip
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_scroll_overlap")
        add_test(NAME flashvm_swf9_reference_bitmapdata_scroll_overlap
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set(folder "${FVM_SWF9_SOURCE_REFERENCE_FIXTURES}/bitmapdata_flood_boundaries")
        add_test(NAME flashvm_swf9_reference_bitmapdata_flood_boundaries
            COMMAND flashvm_test_avm2_pixels "${folder}/Test-v9.swf" "${folder}/output.expected.png" 0)
        set_tests_properties(flashvm_swf9_reference_bitmapdata_draw_alpha_erase_trace
            PROPERTIES LABELS "swf9-reference;swf9-source-reference" TIMEOUT 30)
        set_tests_properties(flashvm_swf9_reference_bitmapdata_draw_colortransform
            flashvm_swf9_reference_bitmapdata_draw_alpha_erase
            flashvm_swf9_reference_stage_mask
            flashvm_swf9_reference_bitmapdata_color_matrix_clip
            flashvm_swf9_reference_bitmapdata_clone_transparency
            flashvm_swf9_reference_bitmapdata_copychannel_clip
            flashvm_swf9_reference_bitmapdata_scroll_overlap
            flashvm_swf9_reference_bitmapdata_flood_boundaries
            PROPERTIES LABELS "swf9-reference;swf9-source-reference;swf9-pixels" TIMEOUT 30)
    endif()
endif()

# EN: Register the video codec's full-frame comparison with its per-channel tolerance.
# RU: Зарегистрировать сравнение целого кадра кодека с допуском на канал.
function(fvm_add_swf9_video_reference codec tolerance)
    set(case "flashvm_swf9_reference_video_colorconversion_${codec}")
    set(folder "${FVM_SWF9_MEDIA_REFERENCE_FIXTURES}/video_colorconversion_${codec}")
    add_test(NAME "${case}" COMMAND flashvm_test_avm2_pixels
        "${folder}/Test-v9.swf" "${folder}/output.expected.png" "${tolerance}")
    set_tests_properties("${case}"
        PROPERTIES LABELS "swf9-reference;swf9-pixels;swf9-media-reference" TIMEOUT 30)
endfunction()

if(FVM_BUILD_TESTS AND FVM_SWF9_MEDIA_REFERENCE_FIXTURES)
    if(NOT TARGET flashvm_test_avm2_pixels OR NOT FVM_ENABLE_MEDIA)
        message(FATAL_ERROR "SWF 9 media references require source references, image codecs, a rasterizer and MEDIA")
    endif()
    fvm_add_swf9_video_reference(h263 4)
    fvm_add_swf9_video_reference(vp6 3)
    fvm_add_swf9_video_reference(vp6a 3)
endif()

if(NOT FVM_BUILD_TESTS OR NOT FVM_SWF9_REFERENCE_FIXTURES)
    return()
endif()

add_custom_target(flashvm_swf9_reference DEPENDS flashvm_tests_avm2_timeline)


# EN: Register both engines through the runner. If lines is specified, copy that
# many complete lines from the upstream trace into the build directory.
# RU: Зарегистрировать проверку обоих движков. При заданном lines скопировать
# указанное число полных строк исходной трассы в каталог сборки.
function(fvm_add_swf9_reference fixture ticks)
    set(folder "${FVM_SWF9_REFERENCE_FIXTURES}/${fixture}")
    set(movie "${folder}/test.swf")
    set(trace "${folder}/output.txt")
    if(ARGC GREATER 2)
        set(lines "${ARGV2}")
        file(READ "${trace}" remaining)
        set(prefix "")
        foreach(line RANGE 1 "${lines}")
            string(FIND "${remaining}" "\n" end)
            if(end LESS 0)
                message(FATAL_ERROR "${trace} ends before line ${line}")
            endif()
            math(EXPR length "${end} + 1")
            string(SUBSTRING "${remaining}" 0 "${length}" current)
            string(APPEND prefix "${current}")
            string(SUBSTRING "${remaining}" "${length}" -1 remaining)
        endforeach()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${trace}")
        set(trace "${CMAKE_CURRENT_BINARY_DIR}/${fixture}-complete-ticks.txt")
        file(WRITE "${trace}" "${prefix}")
    endif()
    add_test(NAME "flashvm_swf9_reference_${fixture}"
        COMMAND flashvm_tests_avm2_timeline --reference "${movie}" "${trace}" "${ticks}")
    set_tests_properties("flashvm_swf9_reference_${fixture}" PROPERTIES LABELS swf9-reference TIMEOUT 30)
endfunction()

fvm_add_swf9_reference(swf_9_goto_in_enter_frame 3)
fvm_add_swf9_reference(swf_9_goto_in_enter_frame_simple 3)
fvm_add_swf9_reference(swf_9_queued_goto_scripts 1)
fvm_add_swf9_reference(movieclip_queued_noop_goto_swf9 2)
fvm_add_swf9_reference(swf_9_queued_goto_scripts_construct 2)
fvm_add_swf9_reference(swf_9_goto_in_added_handler_order 5)
fvm_add_swf9_reference(swf_9_goto_in_construct_frame 3 19)
fvm_add_swf9_reference(swf_9_goto_in_added_handler 5)
fvm_add_swf9_reference(swf_9_goto_in_added_to_stage_handler 5)
fvm_add_swf9_reference(swf_9_goto_in_enter_frame_handler 5)
fvm_add_swf9_reference(swf_9_goto_in_exit_frame_handler 5)
fvm_add_swf9_reference(swf_9_goto_in_frame_constructed_handler 5)
fvm_add_swf9_reference(swf_9_goto_in_removed_from_stage_handler 5)
fvm_add_swf9_reference(swf_9_versioning 1)
