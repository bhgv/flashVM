# Copyright (c) 2026 bhgv
# EN: Register source fixtures compiled by the build-host AS3 tool.
# RU: Регистрировать тестовые ролики, собранные компилятором AS3 машины сборки.

set(fvm_as3_tools "${PROJECT_SOURCE_DIR}/../tools/native-as3")
set(FVM_TEST_NATIVE_AS3 OFF)
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING AND EXISTS "${fvm_as3_tools}/External.cmake")
    set(FVM_TEST_NATIVE_AS3 ON)
    include("${fvm_as3_tools}/External.cmake")
endif()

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
    if(target STREQUAL "flashvm_tests_avm2_zws")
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
    add_test(NAME ${target} COMMAND ${command} "${PROJECT_SOURCE_DIR}/examples/${source}")
endfunction()
