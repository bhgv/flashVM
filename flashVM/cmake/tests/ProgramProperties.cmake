# Copyright (c) 2026 bhgv
# EN: Per-program CTest timeout and explicit skip contracts. Included inside fvm_add_program.
# RU: Временные лимиты и явные пропуски CTest. Включается внутри fvm_add_program.

if(FVM_TEST_NATIVE_AS3 AND DEFINED fvm_as3_source_${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT 300)
elseif(target STREQUAL "flashvm_tests_avm2_container_versions")
    # EN: Run all 90,650 cases together, including unoptimized debug builds.
    # RU: Выполнить все 90 650 случаев вместе, в том числе в отладочных сборках.
    set_tests_properties(${target} PROPERTIES TIMEOUT 600)
else()
    set_tests_properties(${target} PROPERTIES TIMEOUT 30)
endif()
# EN: Preserve the 30 second budget per version, including mixed-domain AIR cases.
# RU: Сохранить лимит 30 секунд на версию, включая разные домены AIR.
if(target STREQUAL "flashvm_tests_avm2_stage3d_zoom")
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "FVM_TEST_STAGE3D_SWF=17")
    foreach(zoom_version RANGE 18 51)
        if(zoom_version GREATER 44 AND zoom_version LESS 50)
            continue()
        endif()
        set(zoom_case "${target}_swf${zoom_version}")
        add_test(NAME "${zoom_case}" COMMAND ${target})
        set_tests_properties("${zoom_case}" PROPERTIES TIMEOUT 30 ENVIRONMENT "FVM_TEST_STAGE3D_SWF=${zoom_version}")
    endforeach()
endif()
# EN: The original test covers SWF9 and SWF10. Isolate later versions under the same deadline.
# RU: Исходный тест охватывает SWF9 и SWF10. Проверять следующие версии отдельно с тем же сроком.
if(target STREQUAL "flashvm_tests_avm2_worker_values")
    foreach(worker_version RANGE 11 43)
        set(worker_case "${target}_swf${worker_version}")
        add_test(NAME "${worker_case}" COMMAND ${target} --worker-swf ${worker_version})
        set_tests_properties("${worker_case}" PROPERTIES TIMEOUT 30)
    endforeach()
endif()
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
      target STREQUAL "flashvm_tests_avm2_viewer3d" OR
      target STREQUAL "flashvm_tests_avm2_viewer_rig" OR
      target STREQUAL "flashvm_tests_avm2_native_document" OR
      target STREQUAL "flashvm_tests_avm2_source_debug" OR
      target STREQUAL "flashvm_tests_avm2_scalar_build" OR
      target STREQUAL "flashvm_tests_avm2_socket_os_ports" OR
      target STREQUAL "flashvm_tests_avm2_output_progress" OR
      target STREQUAL "flashvm_tests_avm2_zws" OR
      target STREQUAL "flashvm_tests_avm2_remove_children" OR
    target STREQUAL "flashvm_tests_avm2_stage3d" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_draw" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_atf" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_multisample" OR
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
if((target STREQUAL "flashvm_tests_avm2_output_progress" OR
    target STREQUAL "flashvm_tests_avm2_stage3d" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_draw" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_atf" OR
    target STREQUAL "flashvm_tests_avm2_stage3d_multisample" OR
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
      target STREQUAL "flashvm_tests_avm2_register_borrows" OR
      target STREQUAL "flashvm_tests_avm2_register_checkpoints" OR
      target STREQUAL "flashvm_tests_avm2_register_objects" OR
      target STREQUAL "flashvm_tests_avm2_register_callee_bounds" OR
      target STREQUAL "flashvm_tests_property_version_exhaustive" OR
      target STREQUAL "flashvm_tests_property_version_exhaustive_execution")
    # Exhaustive graph/attribute/allocation matrices run longer under ASan/UBSan.
    set_tests_properties(${target} PROPERTIES TIMEOUT 180)
endif()
if(target STREQUAL "flashvm_tests_avm2_register_callee_bounds" AND
   FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
   CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    # EN: Require actual machine passages across multiple checkpoints.
    # RU: Потребовать машинное исполнение между последовательными точками опроса.
    add_test(NAME flashvm_tests_avm2_register_sliced_callees_native
             COMMAND ${target} --require-register-sliced-callees)
    add_test(NAME flashvm_tests_avm2_register_selected_receivers_native
             COMMAND ${target} --require-register-selected-receivers)
    add_test(NAME flashvm_tests_avm2_register_selected_classes_native
             COMMAND ${target} --require-register-selected-classes)
    add_test(NAME flashvm_tests_avm2_register_nested_suspend_native
             COMMAND ${target} --require-register-nested-suspend)
endif()
