# Copyright (c) 2026 bhgv
# EN: Register source fixtures compiled by the build-host AS3 tool.
# RU: Регистрировать тестовые ролики, собранные компилятором AS3 машины сборки.

set(fvm_as3_tools "${PROJECT_SOURCE_DIR}/../tools/native-as3")
set(FVM_TEST_NATIVE_AS3 OFF)
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING AND EXISTS "${fvm_as3_tools}/External.cmake")
    set(FVM_TEST_NATIVE_AS3 ON)
    include("${fvm_as3_tools}/External.cmake")
endif()

set(fvm_as3_source_flashvm_tests_avm2_bitmaps "tests/fixtures/avm2/demo")
set(fvm_as3_source_flashvm_tests_avm2_graphics_projective_mesh_render
    "actionscript/swf10_projective_mesh/MeshCamera.as")
set(fvm_as3_version_flashvm_tests_avm2_graphics_projective_mesh_render 10)
set(fvm_as3_source_flashvm_tests_avm2_graphics_projective_paint_render
    "tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_graphics_projective_stroke_render
    "tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as")
set(fvm_as3_version_flashvm_tests_avm2_graphics_projective_paint_render 10)
set(fvm_as3_version_flashvm_tests_avm2_graphics_projective_stroke_render 10)
set(fvm_as3_source_flashvm_tests_avm2_graphics_options_admission
    "tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_remove_children "actionscript/swf13_remove_children/RemoveChildrenMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_gc_hint "actionscript/swf13_gc_hint/GCHintMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_timeline_paths "actionscript/swf13_timeline_paths/TimelinePathMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_net_stream_dispose "actionscript/swf13_net_stream_dispose/NetStreamDisposeMovie.as")
set(fvm_as3_source_flashvm_tests_avm2_zws "actionscript/swf13_zws/ZwsMovie.as")
if(FVM_ENABLE_AGG OR FVM_ENABLE_CAIRO)
    set(fvm_as3_source_flashvm_examples_embedding_movie_raster_poll_main "embedding/movie_raster_poll/RasterShaderPollMovie.as")
    set(fvm_as3_version_flashvm_examples_embedding_movie_raster_poll_main 10)
endif()

# EN: Register the mapped test and build its compiler before the C++ runner.
# RU: Зарегистрировать тест и собрать компилятор до программы запуска на C++.
function(fvm_add_native_as3_test target source)
    find_package(PythonInterp 3 REQUIRED)
    fvm_native_as3_host(compiler compiler_target)
    if(compiler_target)
        add_dependencies(${target} ${compiler_target})
    endif()
    set(command "${PYTHON_EXECUTABLE}")
    if(target STREQUAL "flashvm_tests_avm2_bitmaps")
        add_test(NAME ${target} COMMAND ${command} "${fvm_as3_tools}/check_bitmaps.py"
            --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>" "${PROJECT_SOURCE_DIR}/${source}")
        return()
    elseif(target STREQUAL "flashvm_tests_avm2_graphics_options_admission")
        add_test(NAME ${target} COMMAND ${command} "${fvm_as3_tools}/check_graphics_gate.py"
            --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>" "${PROJECT_SOURCE_DIR}/${source}")
        return()
    elseif(target STREQUAL "flashvm_tests_avm2_zws")
        if(TARGET fvm_test_zws_markerless)
            add_dependencies(${target} fvm_test_zws_markerless)
        endif()
        list(APPEND command "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf13/run_zws.py"
            --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>" ${FVM_ZWS_MARKERLESS_ARGS})
    else()
        set(version "${fvm_as3_version_${target}}")
        if(NOT version)
            set(version 13)
        endif()
        list(APPEND command "${fvm_as3_tools}/run_trace.py"
            --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>" --swf-version "${version}")
    endif()
    if(source MATCHES "^tests/")
        set(document "${PROJECT_SOURCE_DIR}/${source}")
    else()
        set(document "${PROJECT_SOURCE_DIR}/examples/${source}")
    endif()
    add_test(NAME ${target} COMMAND ${command} "${document}")
    # EN: Use each authored camera with every later Player version, retaining the SWF 10 pixel oracle.
    # RU: Проверить каждую камеру во всех последующих версиях Player по эталонным пикселям SWF 10.
    if(target MATCHES "^flashvm_tests_avm2_graphics_projective_.*_render$")
        foreach(later RANGE 11 43)
            set(test_name "${target}_swf${later}")
            add_test(NAME ${test_name} COMMAND "${PYTHON_EXECUTABLE}" "${fvm_as3_tools}/run_trace.py"
                --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>" --swf-version "${later}" "${document}")
            set_tests_properties(${test_name} PROPERTIES TIMEOUT 300)
        endforeach()
    endif()
endfunction()


# EN: Exercise explicit Player and AIR targets, traces and rejected family combinations.
# RU: Проверить явные версии Player и AIR, трассы и отказ при смешении семейств.
function(fvm_add_as3_target_tests target)
    find_package(PythonInterp 3 REQUIRED)
    fvm_native_as3_host(compiler compiler_target)
    if(compiler_target)
        add_dependencies(${target} ${compiler_target})
    endif()
    set(tools --compiler "${compiler}" --runner "$<TARGET_FILE:${target}>")
    set(trace "${PYTHON_EXECUTABLE}" "${fvm_as3_tools}/run_trace.py" ${tools})
    set(examples "${PROJECT_SOURCE_DIR}/examples/actionscript")
    set(implicit "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/demo/ImplicitReceiverMovie.as")
    add_test(NAME flashvm_tests_as3_implicit_receiver COMMAND ${trace} --swf-version 9 "${implicit}")
    add_test(NAME flashvm_tests_as3_air_implicit_receiver COMMAND ${trace} --air-swf-version 51 "${implicit}")
    add_test(NAME flashvm_tests_as3_graphics_options_swf10 COMMAND ${trace} --swf-version 10
        "${PROJECT_SOURCE_DIR}/${fvm_as3_source_flashvm_tests_avm2_graphics_options_admission}")
    add_test(NAME flashvm_tests_as3_projective_mesh
        COMMAND ${trace} --swf-version 10 "${examples}/swf10_projective_mesh/GraphicsProjectiveMeshTutorial.as")
    add_test(NAME flashvm_tests_as3_vector_calls
        COMMAND "${PYTHON_EXECUTABLE}" "${fvm_as3_tools}/check_vectors.py" ${tools}
            "${examples}/swf10_projective_mesh/VectorCalls.as")
    set(compare "${examples}/bitmap_compare/CompareMovie.as")
    foreach(version 9 43)
        add_test(NAME flashvm_tests_as3_compare_swf${version}
            COMMAND ${trace} --swf-version "${version}" "${compare}")
    endforeach()
    add_test(NAME flashvm_tests_as3_compare_air_swf51
        COMMAND ${trace} --air-swf-version 51 "${compare}")
    set(threshold "${examples}/bitmap_threshold/ThresholdMovie.as")
    foreach(version RANGE 9 43)
        add_test(NAME flashvm_tests_as3_threshold_swf${version}
            COMMAND ${trace} --swf-version "${version}" "${threshold}")
    endforeach()
    foreach(version 44 50 51)
        add_test(NAME flashvm_tests_as3_threshold_air_swf${version}
            COMMAND ${trace} --air-swf-version "${version}" "${threshold}")
    endforeach()
    add_test(NAME flashvm_tests_as3_air51_bytes
        COMMAND ${trace} --air-swf-version 51 "${examples}/air51_bytes/AirBytesMovie.as")
    add_test(NAME flashvm_tests_as3_air_profiles
        COMMAND "${PYTHON_EXECUTABLE}" "${fvm_as3_tools}/check_air.py" ${tools} "${threshold}")
endfunction()
