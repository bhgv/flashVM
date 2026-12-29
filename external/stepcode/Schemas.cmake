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
    set(image_mode cxx)
    if(FVM_STEPCODE_C_IMAGES)
        set(image_mode c)
    endif()
    set(dir "${CMAKE_CURRENT_BINARY_DIR}/generated/${profile}-${FVM_STEPCODE_METADATA}-${image_mode}")
    file(MAKE_DIRECTORY "${dir}")
    set(sources "${dir}/SdaiAll.cc" "${dir}/compstructs.cc"
        "${dir}/schema.cc" "${dir}/Sdai${schema}.cc" "${dir}/Sdai${schema}.init.cc")
    set(headers "${dir}/schema.h" "${dir}/Sdaiclasses.h"
        "${dir}/Sdai${schema}.h" "${dir}/Sdai${schema}Names.h")
    set(manifest "${dir}/Sdai${schema}.sources.cmake")
    set(raw_sources ${sources})
    set(image_command)
    set(names_script "${CMAKE_CURRENT_SOURCE_DIR}/ComplexNames.cmake")
    set(image_deps)
    if(FVM_STEPCODE_C_IMAGES)
        list(REMOVE_ITEM sources "${dir}/SdaiAll.cc" "${dir}/compstructs.cc")
        list(APPEND sources "${dir}/generatedSchemaImage.c" "${dir}/generatedComplexImage.c"
            "${dir}/generatedSchemaImage.bridge.cc" "${dir}/generatedComplexImage.bridge.cc")
        list(APPEND headers "${dir}/image_layout.h")
        set(image_script "${CMAKE_CURRENT_SOURCE_DIR}/SplitCImages.cmake")
        set(image_command COMMAND "${CMAKE_COMMAND}" "-DDIR=${dir}"
            "-DUPSTREAM=${FVM_SC_UPSTREAM}" "-DPROFILE=${profile}" -P "${image_script}")
        set(image_deps "${image_script}" "${names_script}"
            "${FVM_SC_UPSTREAM}/include/clstepcore/schemaInit.h"
            "${FVM_SC_UPSTREAM}/include/clstepcore/schemaModule.h"
            "${FVM_SC_UPSTREAM}/include/clstepcore/baseType.h"
            "${FVM_SC_UPSTREAM}/include/clstepcore/attrDescriptor.h"
            "${FVM_SC_UPSTREAM}/include/clstepcore/aggrTypeDescriptor.h"
            "${FVM_SC_UPSTREAM}/include/cldai/sdaiEnum.h")
    elseif(MSVC)
        # EN: Keep the raw output for inspection and compile a short-line C++ copy.
        # RU: Сохранить результат генератора и собрать копию C++ с короткими строками.
        list(REMOVE_ITEM sources "${dir}/compstructs.cc")
        list(APPEND sources "${dir}/complexNames.cc")
        set(image_command COMMAND "${CMAKE_COMMAND}"
            "-DFVM_SC_COMPLEX_INPUT=${dir}/compstructs.cc"
            "-DFVM_SC_COMPLEX_OUTPUT=${dir}/complexNames.cc" -P "${names_script}")
        set(image_deps "${names_script}")
    endif()
    set(outputs ${raw_sources} ${sources} ${headers} "${manifest}")
    list(REMOVE_DUPLICATES outputs)
    add_custom_command(OUTPUT ${outputs}
        COMMAND "${CMAKE_COMMAND}" -E env LC_ALL=C "${FVM_SC_GENERATOR_EXE}"
            -V 2 --late-bound --metadata "${FVM_STEPCODE_METADATA}"
            "${FVM_SC_UPSTREAM}/data/${path}"
        ${image_command}
        DEPENDS ${FVM_SC_GENERATOR_DEP} ${image_deps} "${FVM_SC_UPSTREAM}/data/${path}"
        WORKING_DIRECTORY "${dir}"
        COMMENT "Generating STEPcode ${profile} descriptors"
        VERBATIM)
    set(target "fvm_stepcode_${profile}")
    add_library("${target}" STATIC ${sources} ${headers})
    fvm_stepcode_target("${target}")
    if(FVM_STEPCODE_C_IMAGES)
        set_target_properties("${target}" PROPERTIES C_STANDARD 99)
    endif()
    target_include_directories("${target}" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${dir}")
    target_link_libraries("${target}" PUBLIC fvm_stepcode_runtime)
    target_compile_definitions("${target}" PRIVATE
        "SchemaInit=fvm_stepcode_schema_init_${profile}"
        "InitSchemasAndEnts=fvm_stepcode_init_entities_${profile}"
        "GetModelContents=fvm_stepcode_model_contents_${profile}"
        "gencomplex=fvm_stepcode_complex_${profile}")
    if(FVM_STEPCODE_C_IMAGES AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options("${target}" PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wno-overlength-strings>)
    endif()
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
