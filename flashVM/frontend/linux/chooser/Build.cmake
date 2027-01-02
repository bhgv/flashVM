# Copyright (c) 2026 bhgv
# EN: Build the trusted file window with the workspace AS3 compiler on the build host.
# RU: Собирать доверенное файловое окно компилятором AS3 рабочего дерева на машине сборки.
find_package(PythonInterp 3 REQUIRED)
get_filename_component(chooser_workspace "${PROJECT_SOURCE_DIR}/.." ABSOLUTE)
set(FVM_FILE_DIALOG_SOURCES "${chooser_workspace}/ide/as3" CACHE PATH "Shared AS3 file dialog controls")
set(chooser_root "${FVM_FILE_DIALOG_SOURCES}")
set(chooser_dir "${CMAKE_CURRENT_BINARY_DIR}/generated/chooser")
set(FVM_FILE_DIALOG_SDK "${chooser_workspace}/tools/native-as3" CACHE PATH "Native AS3 host build SDK")
set(chooser_sdk "${FVM_FILE_DIALOG_SDK}")
if(NOT EXISTS "${chooser_root}/FileDialog.as3" OR NOT EXISTS "${chooser_sdk}/movie.py")
  message(FATAL_ERROR "Specify FVM_FILE_DIALOG_SOURCES and FVM_FILE_DIALOG_SDK for the shared SWF window")
endif()

include("${chooser_sdk}/External.cmake")
fvm_native_as3_host(chooser_compiler chooser_compiler_target)

add_custom_command(OUTPUT "${chooser_dir}/file_window.inc" "${chooser_dir}/FileWindow.swf"
  COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/build.py"
    --compiler "${chooser_compiler}" --output "${chooser_dir}"
    --controls "${chooser_root}" --sdk "${chooser_sdk}"
  DEPENDS "${CMAKE_CURRENT_LIST_DIR}/build.py" "${CMAKE_CURRENT_LIST_DIR}/FileWindow.as"
    "${chooser_root}/FileRowView.as3" "${chooser_root}/FileScroll.as3"
    "${chooser_root}/FileDialog.as3" "${chooser_root}/FileTable.as3"
    "${chooser_sdk}/movie.py" "${chooser_compiler}" ${chooser_compiler_target} VERBATIM)
add_custom_target(fvm_file_window DEPENDS "${chooser_dir}/file_window.inc" "${chooser_dir}/FileWindow.swf")
add_dependencies(flashvm_player_host fvm_file_window)

if(FVM_BUILD_TESTS AND FVM_ENABLE_FONTS AND NOT CMAKE_CROSSCOMPILING)
  find_file(FVM_FILE_WINDOW_TEST_FONT NAMES DejaVuSans.ttf LiberationSans-Regular.ttf
    PATHS /usr/share/fonts/truetype/dejavu /usr/share/fonts/truetype/liberation2 /usr/share/fonts/TTF)
  if(FVM_FILE_WINDOW_TEST_FONT)
    add_executable(flashvm_frontend_native_file_window tests/native_file_window.c)
    target_link_libraries(flashvm_frontend_native_file_window PRIVATE flashvm_player_host)
    set_target_properties(flashvm_frontend_native_file_window PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES)
    set(chooser_test_dir "${CMAKE_CURRENT_BINARY_DIR}/native-file-window-test")
    file(MAKE_DIRECTORY "${chooser_test_dir}")
    file(WRITE "${chooser_test_dir}/input.txt" "native chooser fixture\n")
    set(chooser_modes no-jit)
    if(FVM_ENABLE_JIT)
      list(APPEND chooser_modes jit)
    endif()
    foreach(mode IN LISTS chooser_modes)
      add_test(NAME "flashvm_frontend_native_file_window_${mode}"
        COMMAND flashvm_frontend_native_file_window "--${mode}")
      set_tests_properties("flashvm_frontend_native_file_window_${mode}" PROPERTIES
        WORKING_DIRECTORY "${chooser_test_dir}"
        TIMEOUT 45
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;FLASHVM_DEVICE_FONT=${FVM_FILE_WINDOW_TEST_FONT}")
    endforeach()
  endif()
endif()
