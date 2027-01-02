# Copyright (c) 2026 bhgv
# EN: Build portable desktop entry modules independently of test registration.
# RU: Сборка переносимых desktop-модулей независимо от регистрации тестов.
# EN: Uses root/includes/module_headers from the runtime parent; Limbo owns UI logic.
# RU: Использует root/includes/module_headers родителя; UI-логика остаётся в Limbo.

foreach(provider actionscript limbo projection)
    configure_file("${root}/ide/reference/providers/${provider}.tsv"
        "${CMAKE_CURRENT_BINARY_DIR}/help/providers/${provider}.tsv" COPYONLY)
endforeach()
configure_file("${root}/ide/reference/shortcuts.txt" "${CMAKE_CURRENT_BINARY_DIR}/help/shortcuts.txt" COPYONLY)

add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-ide.dis"
    "${CMAKE_CURRENT_BINARY_DIR}/desktop-ide.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -o "${CMAKE_CURRENT_BINARY_DIR}/desktop-ide.dis"
        "${root}/ide/dis/app/desktop.b"
    DEPENDS limbo_dis "${root}/ide/dis/app/desktop.b" "${root}/ide/dis/app/desktop.m"
        "${root}/ide/dis/app/desktop-state.b" "${root}/ide/dis/app/desktop-lifecycle.b"
        "${root}/ide/dis/app/desktop-channels.b" "${root}/ide/dis/app/desktop-notices.b"
        "${root}/ide/dis/app/desktop-presentation.b" "${root}/ide/dis/app/desktop-requests.b"
        "${root}/ide/dis/app/desktop-vector-delivery.b"
        "${root}/ide/dis/app/desktop-dialog.b" "${root}/ide/dis/app/desktop-vector-preview.b"
        "${root}/ide/dis/app/desktop-vector-as3.b" "${root}/ide/dis/app/desktop-gestures.b"
        "${root}/ide/dis/app/desktop-commands.b" "${root}/ide/dis/app/desktop-object-source.b" "${root}/ide/dis/app/desktop-source-tabs.b"
        "${root}/ide/dis/app/desktop-frame-source.b" "${root}/ide/dis/app/desktop-image-import.b" "${root}/ide/dis/app/desktop-library.b" "${root}/ide/dis/app/desktop-appearance.b" "${root}/ide/dis/app/desktop-ink.b"
        "${root}/ide/dis/app/desktop-drop.b" "${root}/ide/dis/app/desktop-palette.b"
        "${root}/ide/dis/app/desktop-profile.b" "${root}/ide/dis/app/desktop-debug.b" "${root}/ide/dis/app/desktop-build.b"
        "${root}/ide/dis/app/desktop-library-removal.b" "${root}/ide/dis/app/desktop-open.b" "${root}/ide/dis/app/desktop-help-project.b"
        "${root}/ide/dis/app/desktop-file-edit.b"
        "${root}/ide/dis/app/desktop-debug-local.b"
        "${root}/ide/dis/app/desktop-debug-as3.b"
        "${root}/ide/dis/app/desktop-debug-attached-sources.b"
        "${root}/ide/dis/app/desktop-debug-diagnostic.b"
        "${root}/ide/dis/app/desktop-script.b"
        "${root}/ide/dis/app/desktop-text.b" "${root}/ide/dis/app/desktop-file-watch.b"
        "${root}/disVM/module/dirnotify.m"
        "${root}/ide/dis/app/desktop-utf8.b" "${root}/disVM/module/filebytes.m"
        "${root}/disVM/module/dirrank.m"
        "${root}/ide/dis/app/desktop-publish.b"
        "${root}/ide/dis/app/desktop-search.b"
        "${root}/ide/dis/app/desktop-viewer-files.b"
        "${root}/ide/dis/app/desktop-file-mask.b"
        "${root}/ide/dis/app/desktop-file-page.b" "${root}/ide/dis/app/desktop-file-rank.b"
        "${root}/ide/dis/app/desktop-actions.b" "${root}/ide/dis/app/desktop-debug-state.b" "${root}/ide/dis/app/desktop-scene-link.b" ${module_headers} VERBATIM)
add_custom_target(disvm_desktop_app ALL DEPENDS
    "${CMAKE_CURRENT_BINARY_DIR}/desktop-ide.dis" "${CMAKE_CURRENT_BINARY_DIR}/desktop-ide.sbl")
add_dependencies(disvm_desktop_app disvm_native_modules)

if(DVM_TERMINAL_LAUNCH_SDK)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fonts/default.ttf"
        COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/assets/fonts/prepare.py"
            "${CMAKE_CURRENT_BINARY_DIR}/fonts/default.ttf"
        DEPENDS "${root}/ide/assets/fonts/prepare.py" "${root}/ide/assets/fonts/SOURCE.json"
        VERBATIM)
    add_custom_target(disvm_editor_font DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/fonts/default.ttf")
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-paired.dis"
        "${CMAKE_CURRENT_BINARY_DIR}/desktop-paired.sbl"
        COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes} -I "${root}/ide/dis/app"
            -o "${CMAKE_CURRENT_BINARY_DIR}/desktop-paired.dis" "${root}/ide/dis/app/desktop-paired.b"
        DEPENDS limbo_dis "${root}/ide/dis/app/desktop-paired.b" "${root}/ide/dis/app/desktop.m"
            "${u}/module/sys.m" "${root}/disVM/module/vfsnative.m" VERBATIM)
    add_custom_target(disvm_desktop_paired ALL DEPENDS
        "${CMAKE_CURRENT_BINARY_DIR}/desktop-paired.dis" "${CMAKE_CURRENT_BINARY_DIR}/desktop-paired.sbl")
    add_dependencies(disvm_desktop_paired disvm_desktop_app disvm_editor_font)
endif()

option(DVM_DESKTOP_BYTECODE "Build the DesktopIDE SWF and its companion assets" OFF)
if(DVM_DESKTOP_BYTECODE)
    if(NOT TARGET disvm_compiler_engine)
        message(FATAL_ERROR "DesktopIDE needs DVM_RUNTIME_COMPILER for its native AS3 widget build")
    endif()
    add_executable(disvm_native_as3_movie "${root}/tools/native-as3/main.c")
    target_link_libraries(disvm_native_as3_movie PRIVATE disvm_compiler_engine)
    set_target_properties(disvm_native_as3_movie PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    add_custom_target(disvm_widget_movies ALL
        COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/widgets/build.py"
            --compiler "$<TARGET_FILE:disvm_native_as3_movie>"
            --output "${CMAKE_CURRENT_BINARY_DIR}/widgets" VERBATIM)
    add_dependencies(disvm_widget_movies disvm_native_as3_movie)
    if(NOT DVM_TERMINAL_LAUNCH_SDK OR NOT DVM_AS_VIEW_COMPILER OR NOT DVM_FIR_COMPILER OR NOT DVM_SWF_LINKER)
        message(FATAL_ERROR "DesktopIDE needs the terminal SDK and the AS2, FIR and SWL build tools")
    endif()
    get_filename_component(paired_fir_directory "${DVM_FIR_COMPILER}" DIRECTORY)
    set(terminal_demo "${CMAKE_CURRENT_BINARY_DIR}/paired-terminal")
    add_custom_command(OUTPUT "${terminal_demo}/terminal.swf" "${terminal_demo}/terminal.dis"
        COMMAND sh "${root}/ide/examples/paired-terminal/build.sh"
            "${DVM_AS_VIEW_COMPILER}" "${paired_fir_directory}" "${DVM_SWF_LINKER}"
            - "$<TARGET_FILE:limbo_dis>" "${root}/disVM" "${terminal_demo}"
        DEPENDS limbo_dis "${DVM_AS_VIEW_COMPILER}" "${DVM_FIR_COMPILER}"
            "${DVM_FIR_OPTIMIZER}" "${DVM_SWF_LINKER}"
            "${root}/ide/examples/paired-terminal/build.sh"
            "${root}/ide/examples/paired-terminal/terminal.as"
            "${root}/ide/examples/paired-terminal/terminal.b"
            "${root}/ide/examples/paired-terminal/panel.svg" VERBATIM)
    add_custom_target(disvm_paired_terminal_demo ALL
        DEPENDS "${terminal_demo}/terminal.swf" "${terminal_demo}/terminal.dis")

    file(GLOB paired_as_sources "${root}/ide/as2/desktop-paired-*.as" "${root}/ide/as2/chrome/*.as")
    file(GLOB_RECURSE paired_tutorials "${root}/ide/tutorials/*.md" "${root}/ide/tutorials/*.svg"
        "${root}/ide/tutorials/catalog.json")
    # EN: A changed menu can introduce new lesson files even under CMake 3.10.
    # RU: Изменение меню может добавить файлы уроков даже под CMake 3.10.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/ide/tutorials/catalog.json")
    # EN: Keep the two editable paired lesson inputs explicit for the 3.10 profile.
    # RU: Явно учесть два редактируемых исходника парного урока в профиле 3.10.
    set(button_lesson_sources
        "${root}/flashVM/examples/embedding/lease_button/LeaseButtonMovie.as"
        "${root}/flashVM/examples/embedding/lease_button/LeaseButtonProvider.b")
    file(GLOB_RECURSE paired_reference "${root}/ide/reference/*.md" "${root}/ide/reference/*.tsv"
        "${root}/ide/reference/*.svg" "${root}/flashVM/doc/*.md")
    list(APPEND paired_reference "${root}/ide/MOVIECLIP-AUTHORING.md" "${root}/ide/MOVIECLIP-AUTHORING.ru.md")
    set(global_packager "${root}/ide/build_global_help.py")
    # EN: Detect newly added documents and changed local diagrams on subsequent builds.
    # RU: Обнаружить новые документы и изменённые локальные схемы при следующих сборках.
    if(NOT CMAKE_VERSION VERSION_LESS "3.12")
        file(GLOB global_root_docs CONFIGURE_DEPENDS "${root}/*.md" "${root}/*.markdown" "${root}/*.rst")
        foreach(global_component docs flashVM disVM ide compiler fir linker lib common examples remote_phy toolchains tools external)
            file(GLOB_RECURSE global_component_docs CONFIGURE_DEPENDS
                "${root}/${global_component}/*.md" "${root}/${global_component}/*.markdown"
                "${root}/${global_component}/*.rst" "${root}/${global_component}/*.svg"
                "${root}/${global_component}/*.html" "${root}/${global_component}/*.htm"
                "${root}/${global_component}/*.pdf" "${root}/${global_component}/*.chm"
                "${root}/${global_component}/*.txt" "${root}/${global_component}/*.1"
                "${root}/${global_component}/*.3" "${root}/${global_component}/*.csv"
                "${root}/${global_component}/*.as" "${root}/${global_component}/*.as1"
                "${root}/${global_component}/*.as2" "${root}/${global_component}/*.as3"
                "${root}/${global_component}/*.b" "${root}/${global_component}/*.m" "${root}/${global_component}/help-project.json"
                "${root}/${global_component}/docs/inventory/*.jsonl")
            list(APPEND global_discovered ${global_component_docs})
        endforeach()
        file(GLOB global_sidecars CONFIGURE_DEPENDS
            "${root}/ide/localizations/*.jsonl" "${root}/ide/help-projections/*.json")
        list(APPEND global_discovered ${global_root_docs} ${global_sidecars})
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env PYTHONDONTWRITEBYTECODE=1
        "${PYTHON_EXECUTABLE}" "${global_packager}" --dependencies
        RESULT_VARIABLE global_result OUTPUT_VARIABLE global_files OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT global_result EQUAL 0)
        message(FATAL_ERROR "Cannot enumerate global help sources")
    endif()
    string(REPLACE "\n" ";" global_files "${global_files}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${global_packager}" ${global_files})
    set(course_packager "${root}/ide/build_course_help.py")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env PYTHONDONTWRITEBYTECODE=1
        "${PYTHON_EXECUTABLE}" "${course_packager}" --dependencies
        RESULT_VARIABLE course_result OUTPUT_VARIABLE course_files OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT course_result EQUAL 0)
        message(FATAL_ERROR "Cannot resolve AS3 course links")
    endif()
    string(REPLACE "\n" ";" course_files "${course_files}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${course_packager}" ${course_files})
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-view.swf" "${CMAKE_CURRENT_BINARY_DIR}/desktop-view.swd"
        COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/build_paired_view.py" "${CMAKE_CURRENT_BINARY_DIR}/desktop-view.swf"
            --as2 "${DVM_AS_VIEW_COMPILER}" --fir "${paired_fir_directory}" --swl "${DVM_SWF_LINKER}" --symbols
        DEPENDS ${paired_as_sources} "${root}/ide/build_paired_view.py" "${root}/ide/build_tutorials.py"
            "${root}/ide/assets/fvm-welcome.svg" "${DVM_AS_VIEW_COMPILER}"
            "${DVM_FIR_COMPILER}" "${DVM_FIR_OPTIMIZER}" "${DVM_SWF_LINKER}" VERBATIM)
    file(GLOB swf9_catalog_cases "${root}/flashVM/scripts/swf9_*cases.py")
    file(GLOB as3_grammar "${root}/compiler/as3/frontend/grammar/*.atg")
    if(DVM_RUNTIME_COMPILER)
        set(help_example_source "${root}/ide/reference/as3/examples/build.b")
        set(help_example_builder "${CMAKE_CURRENT_BINARY_DIR}/desktop-help-examples.dis")
        add_custom_command(OUTPUT "${help_example_builder}"
            COMMAND "$<TARGET_FILE:limbo_dis>" ${includes} -o "${help_example_builder}" "${help_example_source}"
            DEPENDS limbo_dis "${help_example_source}" ${module_headers} VERBATIM)
        file(GLOB help_example_sources "${root}/ide/reference/as3/examples/*.as3")
        set(help_example_args --disvm "$<TARGET_FILE:disvm>" --examples-builder "${help_example_builder}")
        set(help_example_dependencies disvm "${help_example_builder}" ${help_example_sources})
    endif()
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/help-volumes/.manifest"
        COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/build_desktop_help.py" "${CMAKE_CURRENT_BINARY_DIR}/help-volumes" ${help_example_args}
        DEPENDS ${help_example_dependencies} "${root}/ide/build_help_examples.py" ${paired_tutorials} ${paired_reference}
            ${button_lesson_sources} "${root}/ide/reference/shortcuts.txt"
            "${course_packager}" ${course_files} "${global_packager}" ${global_files} ${global_discovered}
            "${root}/ide/build_desktop_help.py" "${root}/ide/help_editable_examples.py" "${root}/ide/help_example_projects.py" "${root}/ide/help_run_catalog.py" "${root}/ide/help_review_catalog.py" "${root}/ide/build_tutorials.py"
            "${root}/ide/build_editor_catalog.py" "${root}/ide/as3_catalog.py" "${root}/ide/editor_reference_data.py"
            "${root}/ide/as3_reference_api.py" "${root}/ide/as3_reference_examples.py"
            "${root}/ide/reference/as3/player9.tsv" "${root}/ide/reference/as3/flashvm.tsv"
            "${root}/flashVM/src/avm2/builtin_names.cpp" "${root}/flashVM/src/avm2/native_library_table.inc"
            "${root}/flashVM/src/avm2/display_options.cpp" "${root}/flashVM/src/avm2/extension_methods.cpp"
            "${root}/flashVM/src/avm2/text_field.cpp" "${root}/flashVM/src/avm2/graphics_gradient.cpp"
            "${root}/flashVM/src/avm2/payload_events.cpp" "${root}/flashVM/src/avm2/loader_values.cpp"
            "${root}/flashVM/src/avm2/keyboard_constants.inc"
            ${swf9_catalog_cases}
            "${root}/ide/reference_parameters.py" "${root}/ide/build_editor_reference.py"
            "${root}/flashVM/VERSION.txt" "${root}/ide/syntax/limbolex.atg"
            "${root}/compiler/as1/frontend/as1.atg" "${root}/compiler/as2/frontend/as2.atg"
            ${as3_grammar} "${root}/compiler/as3/frontend/e4x_markup.inc" ${module_headers} VERBATIM)
    add_custom_target(disvm_desktop_paired_movie ALL DEPENDS
        "${CMAKE_CURRENT_BINARY_DIR}/desktop-view.swf" "${CMAKE_CURRENT_BINARY_DIR}/desktop-view.swd")
    add_custom_target(disvm_desktop_help ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/help-volumes/.manifest")
    add_dependencies(disvm_desktop_paired disvm_desktop_paired_movie disvm_desktop_help)

    if(DVM_RUNTIME_COMPILER)
        set(as3_glob_options "")
        if(NOT CMAKE_VERSION VERSION_LESS "3.12")
            set(as3_glob_options CONFIGURE_DEPENDS)
        endif()
        file(GLOB as3_desktop_sources ${as3_glob_options} "${root}/ide/as3/*.as3" "${root}/ide/as3/*.swlp"
            "${root}/ide/as3/shelf/*.xml")
        set(as3_desktop_movie "${CMAKE_CURRENT_BINARY_DIR}/desktop-view-as3.swf")
        add_custom_command(OUTPUT "${as3_desktop_movie}"
            COMMAND "${PYTHON_EXECUTABLE}" "${root}/ide/build_as3_view.py" "${as3_desktop_movie}"
                --disvm "$<TARGET_FILE:disvm>"
            DEPENDS disvm "${CMAKE_CURRENT_BINARY_DIR}/desktop-as3-build.dis"
                "${root}/ide/build_as3_view.py" "${root}/ide/build_tutorials.py"
                "${root}/ide/assets/fvm-welcome.svg" "${root}/ide/assets/vector-tools.svg"
                "${root}/ide/as2/desktop-paired-svg-toolbar-icons.as"
                "${root}/ide/as3/models/boat/boat.obj" "${root}/ide/as3/models/beacon/beacon.obj"
                "${root}/ide/as3/models/woman/woman.smd" ${as3_desktop_sources} VERBATIM)
        add_custom_target(disvm_desktop_as3_movie ALL DEPENDS "${as3_desktop_movie}")
        add_dependencies(disvm_desktop_paired disvm_desktop_as3_movie)
    endif()
endif()

add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-lifecycle.dis"
    "${CMAKE_CURRENT_BINARY_DIR}/desktop-lifecycle.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes}
        -o "${CMAKE_CURRENT_BINARY_DIR}/desktop-lifecycle.dis" "${root}/ide/dis/examples/desktop-lifecycle/main.b"
    DEPENDS limbo_dis "${root}/ide/dis/examples/desktop-lifecycle/main.b" ${module_headers} VERBATIM)
add_custom_target(disvm_desktop_lifecycle ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/desktop-lifecycle.dis")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-pointer.dis"
    "${CMAKE_CURRENT_BINARY_DIR}/desktop-pointer.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes}
        -o "${CMAKE_CURRENT_BINARY_DIR}/desktop-pointer.dis" "${root}/ide/dis/examples/desktop-pointer/main.b"
    DEPENDS limbo_dis "${root}/ide/dis/examples/desktop-pointer/main.b" ${module_headers} VERBATIM)
add_custom_target(disvm_desktop_pointer_example ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/desktop-pointer.dis")

add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop-clipboard.dis"
    "${CMAKE_CURRENT_BINARY_DIR}/desktop-clipboard.sbl"
    COMMAND "$<TARGET_FILE:limbo_dis>" -g ${includes}
        -o "${CMAKE_CURRENT_BINARY_DIR}/desktop-clipboard.dis" "${root}/ide/dis/examples/desktop-clipboard/main.b"
    DEPENDS limbo_dis "${root}/ide/dis/examples/desktop-clipboard/main.b" ${module_headers} VERBATIM)
add_custom_target(disvm_desktop_clipboard_example ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/desktop-clipboard.dis")
