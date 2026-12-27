# Copyright (c) 2026 bhgv
# EN: Generate selected late-bound STEP descriptors only in the build tree.
# RU: Генерировать только выбранные late-bound дескрипторы STEP вне исходников.

# EN: Add a static library for profile (one of ap203/ap203e2/ap214/ap242).
# The separate initialization symbols allow simultaneous linking, without claiming
# the global upstream registry state is safe for concurrent calls.
# RU: Добавить статическую библиотеку профиля (ap203/ap203e2/ap214/ap242).
# Разные символы инициализации позволяют совместную линковку, но не гарантируют
# параллельную безопасность глобального состояния upstream.
function(fvm_stepcode_add_schema profile)
    if(TARGET "fvm_stepcode_${profile}")
        return()
    endif()
    if(profile STREQUAL "ap203")
        set(schema "CONFIG_CONTROL_DESIGN")
        set(path "ap203/ap203.exp")
    elseif(profile STREQUAL "ap203e2")
        set(schema "AP203_CONFIGURATION_CONTROLLED_3D_DESIGN_OF_MECHANICAL_PARTS_AND_ASSEMBLIES_MIM_LF")
        set(path "ap203e2/ap203e2_mim_lf.exp")
    elseif(profile STREQUAL "ap214")
        set(schema "AUTOMOTIVE_DESIGN")
        set(path "ap214e3/AP214E3_2010.exp")
    elseif(profile STREQUAL "ap242")
        set(schema "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF")
        set(path "ap242/242_mim_lf.exp")
    else()
        message(FATAL_ERROR "Unknown STEPcode schema profile: ${profile}")
    endif()
    set(dir "${CMAKE_CURRENT_BINARY_DIR}/generated/${profile}-${FVM_STEPCODE_METADATA}")
    file(MAKE_DIRECTORY "${dir}")
    set(sources "${dir}/SdaiAll.cc" "${dir}/compstructs.cc"
        "${dir}/schema.cc" "${dir}/Sdai${schema}.cc" "${dir}/Sdai${schema}.init.cc")
    set(headers "${dir}/schema.h" "${dir}/Sdaiclasses.h"
        "${dir}/Sdai${schema}.h" "${dir}/Sdai${schema}Names.h")
    set(manifest "${dir}/Sdai${schema}.sources.cmake")
    add_custom_command(OUTPUT ${sources} ${headers} "${manifest}"
        COMMAND "${CMAKE_COMMAND}" -E env LC_ALL=C "${FVM_SC_GENERATOR_EXE}"
            -V 2 --late-bound --metadata "${FVM_STEPCODE_METADATA}"
            "${FVM_SC_UPSTREAM}/data/${path}"
        DEPENDS ${FVM_SC_GENERATOR_DEP} "${FVM_SC_UPSTREAM}/data/${path}"
        WORKING_DIRECTORY "${dir}"
        COMMENT "Generating STEPcode ${profile} descriptors"
        VERBATIM)
    set(target "fvm_stepcode_${profile}")
    add_library("${target}" STATIC ${sources} ${headers})
    fvm_stepcode_target("${target}")
    target_include_directories("${target}" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${dir}")
    target_link_libraries("${target}" PUBLIC fvm_stepcode_runtime)
    target_compile_definitions("${target}" PRIVATE
        "SchemaInit=fvm_stepcode_schema_init_${profile}"
        "InitSchemasAndEnts=fvm_stepcode_init_entities_${profile}"
        "GetModelContents=fvm_stepcode_model_contents_${profile}"
        "gencomplex=fvm_stepcode_complex_${profile}")
    if(MSVC)
        target_compile_options("${target}" PRIVATE /bigobj)
    endif()

    if(FVM_STEPCODE_TESTS)
        set(test "fvm_stepcode_${profile}_roundtrip")
        add_executable("${test}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/roundtrip.cpp")
        fvm_stepcode_target("${test}")
        target_compile_definitions("${test}" PRIVATE
            "FVM_SC_SCHEMA_NAME=\"${schema}\""
            "FVM_SC_SCHEMA_INIT=fvm_stepcode_schema_init_${profile}")
        target_link_libraries("${test}" PRIVATE "${target}")
        file(MAKE_DIRECTORY "${dir}/test")
        add_test(NAME "${test}" COMMAND "${test}")
        set_tests_properties("${test}" PROPERTIES WORKING_DIRECTORY "${dir}/test")
    endif()
endfunction()
