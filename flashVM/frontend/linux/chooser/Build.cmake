# Copyright (c) 2026 bhgv
# EN: Build the trusted file window with the workspace AS3 compiler on the build host.
# RU: Собирать доверенное файловое окно компилятором AS3 рабочего дерева на машине сборки.
find_package(PythonInterp 3 REQUIRED)
get_filename_component(chooser_workspace "${PROJECT_SOURCE_DIR}/.." ABSOLUTE)
set(chooser_root "${chooser_workspace}/ide/as3")
set(chooser_dir "${CMAKE_CURRENT_BINARY_DIR}/generated/chooser")
set(chooser_sdk "${chooser_workspace}/tools/native-as3")
if(NOT EXISTS "${chooser_root}/WorkspaceDialog.as3" OR NOT EXISTS "${chooser_sdk}/movie.py")
  message(FATAL_ERROR "Linux chooser requires the IDE AS3 sources and native AS3 compiler from the workspace")
endif()

set(FVM_NATIVE_AS3_COMPILER "" CACHE FILEPATH "Existing host native-as3-movie executable")
set(chooser_compiler_target)
if(FVM_NATIVE_AS3_COMPILER)
  set(chooser_compiler "${FVM_NATIVE_AS3_COMPILER}")
else()
  include(ExternalProject)
  set(chooser_tool_build "${CMAKE_CURRENT_BINARY_DIR}/native-as3")
  if(CMAKE_CROSSCOMPILING)
    find_program(FVM_NATIVE_AS3_HOST_CC NAMES cc gcc clang NO_CMAKE_FIND_ROOT_PATH)
    if(NOT FVM_NATIVE_AS3_HOST_CC)
      message(FATAL_ERROR "Linux chooser requires a build-host C compiler or FVM_NATIVE_AS3_COMPILER")
    endif()
  else()
    set(FVM_NATIVE_AS3_HOST_CC "${CMAKE_C_COMPILER}")
  endif()
  set(chooser_compiler "${chooser_tool_build}/native-as3-movie")
  set(chooser_compiler_target fvm_native_as3_tool)
  ExternalProject_Add(fvm_native_as3_tool
    SOURCE_DIR "${chooser_sdk}" BINARY_DIR "${chooser_tool_build}"
    CMAKE_ARGS "-DCMAKE_C_COMPILER=${FVM_NATIVE_AS3_HOST_CC}" "-DCMAKE_BUILD_TYPE=Release"
      "-DCMAKE_POLICY_VERSION_MINIMUM=3.10" "-DBUILD_TESTING=OFF"
    BUILD_COMMAND "${CMAKE_COMMAND}" --build . --config Release --target native-as3-movie
    BUILD_BYPRODUCTS "${chooser_compiler}" BUILD_ALWAYS ON INSTALL_COMMAND "")
endif()

add_custom_command(OUTPUT "${chooser_dir}/file_window.inc" "${chooser_dir}/FileWindow.swf"
  COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/build.py"
    --compiler "${chooser_compiler}" --output "${chooser_dir}"
  DEPENDS "${CMAKE_CURRENT_LIST_DIR}/build.py" "${CMAKE_CURRENT_LIST_DIR}/FileWindow.as"
    "${chooser_sdk}/movie.py" "${chooser_compiler}" ${chooser_compiler_target}
    "${chooser_root}/WorkspaceDialog.as3" "${chooser_root}/ToolbarButton.as3"
    "${chooser_root}/DesktopSkin.as3" "${chooser_workspace}/ide/build_as3_view.py"
    "${chooser_workspace}/ide/build_tutorials.py" "${chooser_workspace}/ide/assets/fvm-welcome.svg"
    "${chooser_workspace}/ide/assets/vector-tools.svg"
    "${chooser_workspace}/ide/as2/desktop-paired-svg-toolbar-icons.as" VERBATIM)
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
        TIMEOUT 20
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;FLASHVM_DEVICE_FONT=${FVM_FILE_WINDOW_TEST_FONT}")
    endforeach()
  endif()
endif()
