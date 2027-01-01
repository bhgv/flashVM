# Optional host application with an in-tree SDL2 build.
fvm_add_sdl2()
configure_file(common/build_version.h.in generated/desktop_build_version.h @ONLY)
# Player.c is also compiled by protocol fixtures; share the generated metadata with each host.
include_directories("${CMAKE_CURRENT_BINARY_DIR}/generated" "${FVM_PLAYER_FIXTURES}")
if(ANDROID)
  set(frontend_os android)
elseif(WIN32)
  set(frontend_os windows)
elseif(APPLE)
  set(frontend_os macos)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(frontend_os linux)
else()
  message(FATAL_ERROR "Desktop frontend currently supports Linux, Windows and macOS")
endif()
option(FVM_PLAYER_HTTP "Enable the optional libcurl HTTP(S) player transport" OFF)
option(FVM_PLAYER_RTMP_LOOPBACK "Enable asynchronous loopback RTMP media in libcurl player builds" OFF)
option(FVM_PLAYER_RTMP_SESSIONS "Enable persistent RTMP sessions in the Linux desktop player" OFF)
option(FVM_PLAYER_RTMP_TLS "Enable verified OpenSSL RTMPS in the Linux desktop player" OFF)
if(FVM_PLAYER_RTMP_TLS AND NOT FVM_PLAYER_RTMP_SESSIONS)
  message(FATAL_ERROR "FVM_PLAYER_RTMP_TLS requires FVM_PLAYER_RTMP_SESSIONS")
endif()
if(FVM_PLAYER_RTMP_LOOPBACK AND NOT FVM_PLAYER_HTTP)
  message(FATAL_ERROR "FVM_PLAYER_RTMP_LOOPBACK requires FVM_PLAYER_HTTP")
endif()
if(FVM_PLAYER_HTTP)
  if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    find_program(FVM_OPENSSL_PROGRAM openssl)
  endif()
  # The legacy libcurl RTMP provider requires the protocol removed from modern curl.
  if(FVM_PLAYER_RTMP_LOOPBACK)
    find_package(CURL 7.62 REQUIRED)
  else()
    fvm_add_external(curl CURL::libcurl)
  endif()
  add_library(flashvm_http_transport STATIC common/http.c common/http_redirect.c common/http_cross_domain.c common/socket_url.c
    ../ports/network/clock.c)
  target_include_directories(flashvm_http_transport PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(flashvm_http_transport PRIVATE flashvm)
  if(TARGET CURL::libcurl)
    target_link_libraries(flashvm_http_transport PUBLIC CURL::libcurl)
  else()
    target_link_libraries(flashvm_http_transport PUBLIC ${CURL_LIBRARIES})
    target_include_directories(flashvm_http_transport PRIVATE ${CURL_INCLUDE_DIRS})
  endif()
  if(FVM_PLAYER_HOST_SHARED OR ANDROID)
    set_target_properties(flashvm_http_transport PROPERTIES POSITION_INDEPENDENT_CODE YES)
  endif()
  # Protocol fixtures also compile player.c directly; use the same optional provider.
  add_definitions(-DFVM_DESKTOP_HTTP)
  if(FVM_PLAYER_RTMP_LOOPBACK)
    target_sources(flashvm_http_transport PRIVATE common/rtmp.c)
    add_definitions(-DFVM_DESKTOP_RTMP_LOOPBACK)
  endif()
  link_libraries(flashvm_http_transport)
endif()
option(FVM_PLAYER_SOCKET_HTTP "Enable native POSIX/Winsock HTTP transport without libcurl" OFF)
if(FVM_PLAYER_RTMP_SESSIONS AND
   (NOT frontend_os STREQUAL "linux" OR (NOT FVM_PLAYER_HTTP AND NOT FVM_PLAYER_SOCKET_HTTP)))
  message(FATAL_ERROR "FVM_PLAYER_RTMP_SESSIONS requires a Linux desktop build with a network loader")
endif()
option(FVM_PLAYER_SOCKET_TLS "Enable verified OpenSSL HTTPS for the native socket transport" OFF)
if(FVM_PLAYER_SOCKET_TLS AND NOT FVM_PLAYER_SOCKET_HTTP)
  message(FATAL_ERROR "FVM_PLAYER_SOCKET_TLS requires FVM_PLAYER_SOCKET_HTTP")
endif()
if(FVM_PLAYER_SOCKET_HTTP)
  if(FVM_PLAYER_HTTP)
    message(FATAL_ERROR "Choose exactly one default HTTP provider: CURL or SOCKET_HTTP")
  endif()
  add_library(flashvm_socket_transport STATIC common/socket_http.c common/socket_url.c common/http_redirect.c common/http_cross_domain.c ../ports/network/clock.c)
  target_link_libraries(flashvm_socket_transport PUBLIC flashvm)
  if(NOT FVM_ENABLE_OS_PORTS)
    target_sources(flashvm_socket_transport PRIVATE ../ports/network/socket.c)
  endif()
  target_include_directories(flashvm_socket_transport PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common ${PROJECT_SOURCE_DIR}/include)
  if(FVM_PLAYER_SOCKET_TLS)
    fvm_add_external(aws-lc OpenSSL::SSL)
    fvm_use_tls_headers(../ports/network/tls_openssl.c)
    target_sources(flashvm_socket_transport PRIVATE ../ports/network/tls_openssl.c)
    target_compile_definitions(flashvm_socket_transport PRIVATE FVM_DESKTOP_SOCKET_TLS)
    target_link_libraries(flashvm_socket_transport PUBLIC OpenSSL::SSL OpenSSL::Crypto)
  endif()
  if(WIN32)
    target_link_libraries(flashvm_socket_transport PUBLIC ws2_32)
  endif()
  if(FVM_PLAYER_HOST_SHARED OR ANDROID)
    set_target_properties(flashvm_socket_transport PROPERTIES POSITION_INDEPENDENT_CODE YES)
  endif()
  add_definitions(-DFVM_DESKTOP_SOCKET_HTTP)
  link_libraries(flashvm_socket_transport)
endif()
set(player_host_type STATIC)
if(FVM_PLAYER_HOST_SHARED)
  set(player_host_type SHARED)
endif()
# A native IDE can link the same synchronous implementation without a CLI entrypoint.
add_library(flashvm_player_host ${player_host_type} common/resource_frame.c common/resource_state.c common/resource_control.c common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c common/options.c common/sdl_window.c
  common/audio.c common/audio_trace.c)
target_include_directories(flashvm_player_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_link_libraries(flashvm_player_host PUBLIC flashvm SDL2::SDL2)
# CMake 3.10 requires modifying link dependencies in the target's own directory.
if(TARGET flashvm_styx_player)
  include("${PROJECT_SOURCE_DIR}/../disVM/native/media/InputSDL.cmake")
  target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_DVI1_PROVIDER)
  target_link_libraries(flashvm_player_host PUBLIC disvm_input_sdl)
  if(FVM_PLAYER_HOST_SHARED)
    set_target_properties(disvm_input_tree disvm_input_sdl PROPERTIES POSITION_INDEPENDENT_CODE YES)
  endif()
endif()
# EN: Hardware provider belongs only to the real host, not synthetic player fixtures.
# RU: Устройства подключает настоящий хост, не синтетические player fixtures.
target_sources(flashvm_player_host PRIVATE ${PROJECT_SOURCE_DIR}/src/multimedia/input/sdl_game_input.c)
target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_GAME_INPUT)
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_sdl_game_input tests/sdl_game_input.cpp
    ${PROJECT_SOURCE_DIR}/src/multimedia/input/sdl_game_input.c)
  target_link_libraries(flashvm_frontend_sdl_game_input PRIVATE flashvm SDL2::SDL2)
  add_test(NAME flashvm_frontend_sdl_game_input COMMAND flashvm_frontend_sdl_game_input)
  set_tests_properties(flashvm_frontend_sdl_game_input PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
  add_executable(flashvm_frontend_sdl_avm2_game_input
    ${PROJECT_SOURCE_DIR}/tests/avm2_game_input.cpp
    ${PROJECT_SOURCE_DIR}/src/multimedia/input/sdl_game_input.c)
  target_compile_definitions(flashvm_frontend_sdl_avm2_game_input PRIVATE FVM_TEST_SDL_GAME_INPUT)
  target_link_libraries(flashvm_frontend_sdl_avm2_game_input PRIVATE flashvm SDL2::SDL2)
  add_test(NAME flashvm_frontend_sdl_avm2_game_input COMMAND flashvm_frontend_sdl_avm2_game_input)
  set_tests_properties(flashvm_frontend_sdl_avm2_game_input PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)

endif()

if(TARGET flashvm_styxrpc AND UNIX AND NOT ANDROID AND FVM_ENABLE_OS_PORTS)
  target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_STYX_CHANNELS)
  target_link_libraries(flashvm_player_host PRIVATE flashvm_styxrpc)
endif()
if(FVM_PLAYER_RTMP_SESSIONS)
  fvm_add_external(librtmp fvm_librtmp)
  find_package(Threads REQUIRED)
  target_sources(flashvm_player_host PRIVATE linux/rtmp_sessions.c linux/rtmp_session_net.c
    linux/rtmp_session_amf.c linux/rtmp_session_flv.c linux/rtmp_session_receive.c
    linux/rtmp_session_queue.c linux/rtmp_session_send.c
    ${PROJECT_SOURCE_DIR}/src/multimedia/audio/sdl_microphone.c)
  target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_RTMP_SESSIONS)
  target_link_libraries(flashvm_player_host PRIVATE fvm_librtmp Threads::Threads)
  if(FVM_PLAYER_RTMP_TLS)
    fvm_add_external(aws-lc OpenSSL::SSL)
    fvm_use_tls_headers(linux/rtmp_session_tls.c)
    target_sources(flashvm_player_host PRIVATE linux/rtmp_session_tls.c)
    target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_RTMP_TLS)
    target_link_libraries(flashvm_player_host PRIVATE OpenSSL::SSL)
  endif()
endif()
# EN: Check the actual linked source SDK, not a system libcurl or a compile flag.
# RU: Проверить реально связанный SDK из исходников, не системный curl или флаг.
if(FVM_BUILD_TESTS AND FVM_PLAYER_HTTP AND NOT FVM_PLAYER_RTMP_LOOPBACK AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_bundled_network_sdk tests/bundled_network_sdk.c)
  target_link_libraries(flashvm_frontend_bundled_network_sdk PRIVATE CURL::libcurl)
  if(FVM_PLAYER_RTMP_SESSIONS)
    target_compile_definitions(flashvm_frontend_bundled_network_sdk PRIVATE FVM_TEST_BUNDLED_RTMP)
    target_link_libraries(flashvm_frontend_bundled_network_sdk PRIVATE fvm_librtmp)
  endif()
  add_test(NAME flashvm_frontend_bundled_network_sdk COMMAND flashvm_frontend_bundled_network_sdk)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ANDROID)
  target_sources(flashvm_player_host PRIVATE linux/camera.c linux/camera_device.c)
  target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_V4L2_CAMERA)
  include(linux/chooser/Build.cmake)
  target_sources(flashvm_player_host PRIVATE linux/file_chooser.c linux/file_chooser_gtk.c linux/file_chooser_swf.c linux/file_transfer.c linux/file_save_worker.c)
  target_compile_definitions(flashvm_player_host PRIVATE FVM_DESKTOP_FILE_CHOOSER)
endif()
if(FVM_PLAYER_HOST_SHARED)
  target_compile_definitions(flashvm_player_host PUBLIC FVM_DESKTOP_SHARED PRIVATE FVM_DESKTOP_BUILD)
endif()
if(FVM_PLAYER_HTTP)
  target_link_libraries(flashvm_player_host PUBLIC flashvm_http_transport)
endif()
if(FVM_PLAYER_SOCKET_HTTP)
  target_link_libraries(flashvm_player_host PUBLIC flashvm_socket_transport)
endif()
set_target_properties(flashvm_player_host PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS YES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
if(ANDROID)
  set_target_properties(flashvm_player_host PROPERTIES POSITION_INDEPENDENT_CODE YES)
endif()
set(frontend_sources ${frontend_os}/main.c)
if(ANDROID)
  add_library(flashvm_player SHARED ${frontend_sources})
  set_target_properties(flashvm_player PROPERTIES OUTPUT_NAME flashvm_android)
else()
  add_executable(flashvm_player ${frontend_sources})
endif()
target_link_libraries(flashvm_player PRIVATE flashvm_player_host)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ANDROID)
  # Portable binary packages put the SDL runtime next to the player in lib/.
  set_target_properties(flashvm_player PROPERTIES BUILD_WITH_INSTALL_RPATH YES INSTALL_RPATH "$ORIGIN;$ORIGIN/lib")
endif()
if(WIN32)
  target_link_libraries(flashvm_player PRIVATE shell32)
endif()
set_target_properties(flashvm_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
if(FVM_BUILD_TESTS AND NOT ANDROID)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # EN: Real descriptor reads are independent of GTK display and HTTP.
    # RU: Реальное чтение дескрипторов не зависит от дисплея GTK и HTTP.
    add_executable(flashvm_frontend_local_file_test tests/native_file_local.c)
    target_link_libraries(flashvm_frontend_local_file_test PRIVATE flashvm_player_host)
    set_target_properties(flashvm_frontend_local_file_test PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    add_test(NAME flashvm_native_local_file COMMAND flashvm_frontend_local_file_test)
    set_tests_properties(flashvm_native_local_file PROPERTIES TIMEOUT 30)
    add_executable(flashvm_frontend_local_save_test tests/native_file_save.c)
    target_link_libraries(flashvm_frontend_local_save_test PRIVATE flashvm_player_host)
    set_target_properties(flashvm_frontend_local_save_test PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    add_test(NAME flashvm_native_local_save COMMAND flashvm_frontend_local_save_test)
    set_tests_properties(flashvm_native_local_save PROPERTIES TIMEOUT 30)
  endif()
  add_executable(flashvm_frontend_playback_control tests/playback_control.c)
  target_link_libraries(flashvm_frontend_playback_control PRIVATE flashvm_player_host)
  add_executable(flashvm_frontend_playback_policy tests/playback_policy.c common/playback.c)
  target_include_directories(flashvm_frontend_playback_policy PRIVATE ${PROJECT_SOURCE_DIR}/include)
  add_test(NAME flashvm_frontend_playback_policy COMMAND flashvm_frontend_playback_policy)
  if(MSVC)
    target_compile_options(flashvm_frontend_playback_policy PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_playback_policy PRIVATE -UNDEBUG)
  endif()

  add_executable(flashvm_frontend_options tests/options.c common/options.c)
  target_include_directories(flashvm_frontend_options PRIVATE ../include)
  set_target_properties(flashvm_frontend_options PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_options PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_options PRIVATE -UNDEBUG)
  endif()
  add_executable(flashvm_frontend_keyboard tests/keyboard.c)
  target_link_libraries(flashvm_frontend_keyboard PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_keyboard PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_keyboard PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_keyboard PRIVATE -UNDEBUG)
  endif()
  add_executable(flashvm_frontend_pointer tests/pointer.c)
  target_link_libraries(flashvm_frontend_pointer PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_pointer PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_pointer PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_pointer PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_pointer COMMAND flashvm_frontend_pointer)
  # EN: Keep the independent SWF8 wire records outside the source tree.
  # RU: Собирать независимые эталонные записи SWF8 вне дерева исходников.
  set(clip_fixture_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
  add_custom_command(
    OUTPUT "${clip_fixture_dir}/clip_input_movie.h" "${clip_fixture_dir}/clip_keypress_movie.h"
    COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_clip_movies.py"
      --output "${clip_fixture_dir}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_clip_movies.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/broadcaster.py"
    VERBATIM)
  add_custom_target(fvm_frontend_clip_movies
    DEPENDS "${clip_fixture_dir}/clip_input_movie.h" "${clip_fixture_dir}/clip_keypress_movie.h")
  add_executable(flashvm_frontend_clip_input tests/clip_input.c)
  add_dependencies(flashvm_frontend_clip_input fvm_frontend_clip_movies)
  target_link_libraries(flashvm_frontend_clip_input PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_clip_input PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_clip_input PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_clip_input PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_clip_input COMMAND flashvm_frontend_clip_input)
  add_executable(flashvm_frontend_clip_keypress tests/clip_keypress.c)
  add_dependencies(flashvm_frontend_clip_keypress fvm_frontend_clip_movies)
  target_link_libraries(flashvm_frontend_clip_keypress PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_clip_keypress PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_clip_keypress PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_clip_keypress PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_clip_keypress COMMAND flashvm_frontend_clip_keypress)
  add_executable(flashvm_frontend_keyboard_movie tests/keyboard_movie.cpp)
  target_link_libraries(flashvm_frontend_keyboard_movie PRIVATE flashvm)
  set_target_properties(flashvm_frontend_keyboard_movie PROPERTIES CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_keyboard_movie PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_keyboard_movie PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_keyboard_movie COMMAND flashvm_frontend_keyboard_movie
    ${FVM_PLAYER_FIXTURES}/animation_audio/02-input-audio.swf)
  add_test(NAME flashvm_frontend_keyboard COMMAND flashvm_frontend_keyboard)
  add_test(NAME flashvm_frontend_options COMMAND flashvm_frontend_options)
  add_test(NAME flashvm_player_help COMMAND flashvm_player --help)
  # FindPython3 starts at CMake 3.12; retain standalone 3.10 builds.
  if(CMAKE_VERSION VERSION_LESS "3.12")
    find_package(PythonInterp 3 REQUIRED)
    set(Python3_EXECUTABLE "${PYTHON_EXECUTABLE}")
    set(Python3_Interpreter_FOUND "${PYTHONINTERP_FOUND}")
  else()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
  endif()
  if(NOT CMAKE_CROSSCOMPILING)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      foreach(mode interpreter jit)
        add_test(NAME flashvm_native_camera_ungranted_${mode} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/native_camera.py $<TARGET_FILE:flashvm_player> --${mode} ungranted)
        set_tests_properties(flashvm_native_camera_ungranted_${mode} PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77)
        add_test(NAME flashvm_native_camera_${mode} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/native_camera.py $<TARGET_FILE:flashvm_player> --${mode})
        set_tests_properties(flashvm_native_camera_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
      endforeach()
    endif()
    if(FVM_PLAYER_RTMP_LOOPBACK AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
      find_program(FVM_RTMP_FFMPEG ffmpeg)
      if(FVM_RTMP_FFMPEG)
        foreach(mode interpreter jit)
          add_test(NAME flashvm_rtmp_loopback_${mode} COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_loopback.py $<TARGET_FILE:flashvm_player>
            ${FVM_RTMP_FFMPEG} --${mode})
          set_tests_properties(flashvm_rtmp_loopback_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
        endforeach()
      endif()
    endif()
    if(FVM_PLAYER_RTMP_SESSIONS)
      find_program(FVM_OPENSSL_PROGRAM openssl)
      foreach(mode interpreter jit)
        add_test(NAME flashvm_rtmp_sessions_${mode} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_sessions.py $<TARGET_FILE:flashvm_player> --${mode})
        set_tests_properties(flashvm_rtmp_sessions_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
        if(FVM_SWF9_FIXTURES)
          add_test(NAME flashvm_rtmp_remote_shared_${mode} COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_remote_shared.py $<TARGET_FILE:flashvm_player> --${mode}
            "${FVM_SWF9_FIXTURES}/Player9RemoteShared-false.swf")
          set_tests_properties(flashvm_rtmp_remote_shared_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
        endif()
        foreach(transport ipv6 camera)
          add_test(NAME flashvm_rtmp_${transport}_${mode} COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_commands.py $<TARGET_FILE:flashvm_player> --${mode} ${transport})
          set_tests_properties(flashvm_rtmp_${transport}_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
        endforeach()
        set_tests_properties(flashvm_rtmp_camera_${mode} PROPERTIES RUN_SERIAL TRUE)
        add_test(NAME flashvm_rtmp_microphone_${mode} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_microphone.py $<TARGET_FILE:flashvm_player> --${mode})
        set_tests_properties(flashvm_rtmp_microphone_${mode} PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
        add_test(NAME flashvm_rtmp_microphone_camera_${mode} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_microphone.py $<TARGET_FILE:flashvm_player> --${mode} camera)
        set_tests_properties(flashvm_rtmp_microphone_camera_${mode} PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
        if(FVM_PLAYER_RTMP_TLS AND FVM_OPENSSL_PROGRAM)
          add_test(NAME flashvm_rtmp_tls_${mode} COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/rtmp_commands.py $<TARGET_FILE:flashvm_player> --${mode} tls ${FVM_OPENSSL_PROGRAM})
          set_tests_properties(flashvm_rtmp_tls_${mode} PROPERTIES TIMEOUT 55 SKIP_RETURN_CODE 77)
        endif()
      endforeach()
    endif()
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_muted_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/muted_movies.py $<TARGET_FILE:flashvm_player>
        ${FVM_PLAYER_FIXTURES}/animation_audio --${mode})
      set_tests_properties(flashvm_player_muted_${mode} PROPERTIES TIMEOUT 60)
    endforeach()
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_broadcaster_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/broadcaster.py $<TARGET_FILE:flashvm_player> --${mode})
      set_tests_properties(flashvm_player_broadcaster_${mode} PROPERTIES TIMEOUT 90)
    endforeach()
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_import_assets_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/import_assets.py $<TARGET_FILE:flashvm_player> --${mode})
      set_tests_properties(flashvm_player_import_assets_${mode} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
      add_test(NAME flashvm_player_clip_actions_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/clip_actions.py $<TARGET_FILE:flashvm_player> --${mode})
      set_tests_properties(flashvm_player_clip_actions_${mode} PROPERTIES TIMEOUT 90)
      add_test(NAME flashvm_player_timers_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/timers.py $<TARGET_FILE:flashvm_player> --${mode})
      set_tests_properties(flashvm_player_timers_${mode} PROPERTIES TIMEOUT 90)
    endforeach()
    add_executable(flashvm_frontend_clip_player ${frontend_os}/main.c common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c
      common/options.c common/audio.c common/audio_trace.c tests/clip_player.c)
    target_link_libraries(flashvm_frontend_clip_player PRIVATE flashvm SDL2::SDL2)
    if(WIN32)
      target_link_libraries(flashvm_frontend_clip_player PRIVATE shell32)
    endif()
    set_target_properties(flashvm_frontend_clip_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_clip_input_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/clip_input_player.py $<TARGET_FILE:flashvm_frontend_clip_player> --${mode})
      set_tests_properties(flashvm_player_clip_input_${mode} PROPERTIES TIMEOUT 90)
      add_test(NAME flashvm_player_clip_input_methods_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/clip_input_methods.py $<TARGET_FILE:flashvm_frontend_clip_player> --${mode})
      set_tests_properties(flashvm_player_clip_input_methods_${mode} PROPERTIES TIMEOUT 90)
      add_test(NAME flashvm_player_clip_keypress_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/clip_keypress.py $<TARGET_FILE:flashvm_frontend_clip_player> --${mode})
      set_tests_properties(flashvm_player_clip_keypress_${mode} PROPERTIES TIMEOUT 90)
    endforeach()
    set_tests_properties(flashvm_player_clip_input_jit flashvm_player_clip_input_methods_jit flashvm_player_clip_keypress_jit PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(flashvm_frontend_update_capture ${frontend_os}/main.c common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c
      common/options.c common/audio.c common/audio_trace.c tests/update_capture.c)
    target_link_libraries(flashvm_frontend_update_capture PRIVATE flashvm SDL2::SDL2)
    if(WIN32)
      target_link_libraries(flashvm_frontend_update_capture PRIVATE shell32)
    endif()
    set_target_properties(flashvm_frontend_update_capture PROPERTIES
      C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_update_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/update_after_event.py $<TARGET_FILE:flashvm_player> --${mode} sdl)
      add_test(NAME flashvm_capture_update_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/update_after_event.py $<TARGET_FILE:flashvm_frontend_update_capture> --${mode} capture)
      set_tests_properties(flashvm_player_update_${mode} flashvm_capture_update_${mode} PROPERTIES TIMEOUT 90)
    endforeach()
    set_tests_properties(flashvm_player_update_jit flashvm_capture_update_jit PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(flashvm_player_clip_actions_jit PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(flashvm_player_timers_jit PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(flashvm_player_broadcaster_jit PROPERTIES SKIP_RETURN_CODE 77)
    set_tests_properties(flashvm_player_muted_jit PROPERTIES SKIP_RETURN_CODE 77)
  endif()
  add_test(NAME flashvm_player_audio_assets COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_assets.py "${FVM_PLAYER_FIXTURES}/animation_audio")
endif()

# Native display tests are opt-in: CI without a display must not silently count dummy-video runs.
option(FVM_DESKTOP_WINDOW_TESTS "Run real desktop window/presentation smoke tests" OFF)
if(FVM_BUILD_TESTS AND FVM_DESKTOP_WINDOW_TESTS AND NOT CMAKE_CROSSCOMPILING)
  # FindPython3 starts at CMake 3.12; retain standalone 3.10 builds.
  if(CMAKE_VERSION VERSION_LESS "3.12")
    find_package(PythonInterp 3 REQUIRED)
    set(Python3_EXECUTABLE "${PYTHON_EXECUTABLE}")
    set(Python3_Interpreter_FOUND "${PYTHONINTERP_FOUND}")
  else()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
  endif()
  add_executable(flashvm_frontend_window_test tests/window.c)
  target_link_libraries(flashvm_frontend_window_test PRIVATE flashvm SDL2::SDL2)
  if(MSVC)
    target_compile_options(flashvm_frontend_window_test PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_window_test PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_desktop_window_pixels COMMAND flashvm_frontend_window_test)
  add_test(NAME flashvm_desktop_playback COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_desktop_window_pixels flashvm_desktop_playback PROPERTIES TIMEOUT 60)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND (FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP))
    foreach(mode interpreter jit)
      add_test(NAME flashvm_native_file_chooser_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/native_file_chooser.py $<TARGET_FILE:flashvm_player> --${mode})
      add_test(NAME flashvm_native_file_transfer_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/native_file_transfer.py $<TARGET_FILE:flashvm_player> --${mode})
      set_tests_properties(flashvm_native_file_chooser_${mode} PROPERTIES TIMEOUT 75 SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
      set_tests_properties(flashvm_native_file_transfer_${mode} PROPERTIES TIMEOUT 100 SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
    endforeach()
  endif()
endif()

# Explicit Linux X11 input/pixel acceptance for the delivered demo files; requires Pillow/xdotool.
option(FVM_DESKTOP_DEMO_TESTS "Run X11 input/pixel demo acceptance with real SDL and dummy audio" OFF)
if(FVM_BUILD_TESTS AND FVM_DESKTOP_DEMO_TESTS AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  if(NOT FVM_ENABLE_SDL_AUDIO OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Demo input acceptance requires Linux X11 and FVM_ENABLE_SDL_AUDIO")
  endif()
  # FindPython3 starts at CMake 3.12; retain standalone 3.10 builds.
  if(CMAKE_VERSION VERSION_LESS "3.12")
    find_package(PythonInterp 3 REQUIRED)
    set(Python3_EXECUTABLE "${PYTHON_EXECUTABLE}")
    set(Python3_Interpreter_FOUND "${PYTHONINTERP_FOUND}")
  else()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
  endif()
  find_program(FVM_XDOTOOL xdotool)
  if(NOT FVM_XDOTOOL)
    message(FATAL_ERROR "FVM_DESKTOP_DEMO_TESTS requires xdotool (or set FVM_XDOTOOL)")
  endif()
  add_test(NAME flashvm_player_demo_movies COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/demo_movies.py $<TARGET_FILE:flashvm_player> ${FVM_XDOTOOL} "${FVM_PLAYER_FIXTURES}/animation_audio")
  set_tests_properties(flashvm_player_demo_movies PROPERTIES TIMEOUT 60)
endif()

# Root events and actual AVM1 StopSounds share the real SDL output, with no hardware claim.
if(FVM_BUILD_TESTS AND FVM_DESKTOP_WINDOW_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_test(NAME flashvm_player_stop_sounds COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stop_sounds.py $<TARGET_FILE:flashvm_player> "${FVM_PLAYER_FIXTURES}/animation_audio/03-stop-sounds.swf")
  set_tests_properties(flashvm_player_stop_sounds PROPERTIES TIMEOUT 30)
endif()

# Native-only producer progress is independent of a deliberately stalled VM/render thread.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_executable(flashvm_frontend_stream_prepare_failure tests/stream_prepare_failure.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_prepare_failure PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_stream_prepare_failure PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_prepare_failure PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_prepare_failure PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_prepare_failure COMMAND flashvm_frontend_stream_prepare_failure)
  set_tests_properties(flashvm_frontend_stream_prepare_failure PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 20)
  if(NOT FVM_PLAYER_HOST_SHARED)
    # Direct driver symbols satisfy the static host's audio references before its archive member.
    add_executable(flashvm_frontend_stream_budget_player ${frontend_sources} tests/stream_budget_player.c common/options.c)
    target_compile_definitions(flashvm_frontend_stream_budget_player PRIVATE FVM_DESKTOP_AUDIO_PREPARED_BYTES=65536UL)
    target_link_libraries(flashvm_frontend_stream_budget_player PRIVATE flashvm_player_host)
    set_target_properties(flashvm_frontend_stream_budget_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    add_test(NAME flashvm_player_stream_budget COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_budget.py $<TARGET_FILE:flashvm_frontend_stream_budget_player>)
    set_tests_properties(flashvm_player_stream_budget PROPERTIES TIMEOUT 30)
  endif()
  add_executable(flashvm_frontend_stream_budget tests/stream_budget.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_budget PRIVATE flashvm SDL2::SDL2)
  target_compile_definitions(flashvm_frontend_stream_budget PRIVATE FVM_DESKTOP_AUDIO_PREPARED_BYTES=65536UL)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_budget PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_budget PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_budget COMMAND flashvm_frontend_stream_budget)
  set_tests_properties(flashvm_frontend_stream_budget PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
  # Deterministic backend consumption drives the actual C89 refill without wall-clock races.
  add_executable(flashvm_frontend_stream_refill tests/stream_refill.cpp tests/stream_refill.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_refill PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_stream_refill PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_refill PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_refill PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_refill COMMAND flashvm_frontend_stream_refill)
  set_tests_properties(flashvm_frontend_stream_refill PROPERTIES TIMEOUT 10)
  add_test(NAME flashvm_frontend_stream_recovery_trace COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_recovery_trace.py $<TARGET_FILE:flashvm_frontend_stream_refill>)
  set_tests_properties(flashvm_frontend_stream_recovery_trace PROPERTIES TIMEOUT 10)
  add_executable(flashvm_frontend_stream_pending tests/stream_pending.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_pending PRIVATE flashvm SDL2::SDL2)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_pending PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_pending PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_pending COMMAND flashvm_frontend_stream_pending)
  set_tests_properties(flashvm_frontend_stream_pending PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
  add_executable(flashvm_frontend_stream_worker tests/stream_worker.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_worker PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_stream_worker PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_worker PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_worker PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_worker COMMAND flashvm_frontend_stream_worker)
  set_tests_properties(flashvm_frontend_stream_worker PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 15)
  add_executable(flashvm_frontend_stream_mp3_seek tests/stream_mp3_seek.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_stream_mp3_seek PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_stream_mp3_seek PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_stream_mp3_seek PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_stream_mp3_seek PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_stream_mp3_seek COMMAND flashvm_frontend_stream_mp3_seek)
  set_tests_properties(flashvm_frontend_stream_mp3_seek PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 15)
  add_executable(flashvm_frontend_queued_identity tests/queued_identity.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_queued_identity PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_queued_identity PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_queued_identity PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_queued_identity PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_queued_identity COMMAND flashvm_frontend_queued_identity)
  set_tests_properties(flashvm_frontend_queued_identity PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
  add_executable(flashvm_frontend_voice_clone_workers tests/voice_clone_workers.cpp)
  target_link_libraries(flashvm_frontend_voice_clone_workers PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_voice_clone_workers PROPERTIES CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_voice_clone_workers PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_voice_clone_workers PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_voice_clone_workers COMMAND flashvm_frontend_voice_clone_workers)
  set_tests_properties(flashvm_frontend_voice_clone_workers PROPERTIES TIMEOUT 10)
  add_executable(flashvm_frontend_mp3_preflight tests/mp3_preflight.cpp tests/mp3_preflight.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_mp3_preflight PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_mp3_preflight PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_mp3_preflight PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_mp3_preflight PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_mp3_preflight COMMAND flashvm_frontend_mp3_preflight)
  set_tests_properties(flashvm_frontend_mp3_preflight PROPERTIES TIMEOUT 10)
  add_executable(flashvm_frontend_event_prepare_worker tests/event_prepare_worker.cpp tests/event_prepare_worker.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_event_prepare_worker PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_event_prepare_worker PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_event_prepare_worker PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_event_prepare_worker PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_event_prepare_worker COMMAND flashvm_frontend_event_prepare_worker)
  set_tests_properties(flashvm_frontend_event_prepare_worker PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
  add_executable(flashvm_frontend_audio_event_budget tests/event_budget.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_audio_event_budget PRIVATE flashvm SDL2::SDL2)
  target_compile_definitions(flashvm_frontend_audio_event_budget PRIVATE FVM_DESKTOP_AUDIO_EVENT_BYTES=65536UL)
  set_target_properties(flashvm_frontend_audio_event_budget PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_audio_event_budget PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_audio_event_budget PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_audio_event_budget COMMAND flashvm_frontend_audio_event_budget)
  set_tests_properties(flashvm_frontend_audio_event_budget PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
  add_executable(flashvm_frontend_audio_worker tests/audio_worker.cpp common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_audio_worker PRIVATE flashvm SDL2::SDL2)
  if(MSVC)
    target_compile_options(flashvm_frontend_audio_worker PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_audio_worker PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_audio_worker COMMAND flashvm_frontend_audio_worker)
  set_tests_properties(flashvm_frontend_audio_worker PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
endif()

# SDL/Android may enlarge the device block; reserve sizing must use obtained geometry.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_executable(flashvm_frontend_audio_large_quantum tests/audio_worker.cpp tests/audio_large_quantum.c common/audio_trace.c)
  target_compile_definitions(flashvm_frontend_audio_large_quantum PRIVATE FVM_TEST_NATIVE_QUANTUM=8192)
  target_link_libraries(flashvm_frontend_audio_large_quantum PRIVATE flashvm SDL2::SDL2)
  if(MSVC)
    target_compile_options(flashvm_frontend_audio_large_quantum PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_audio_large_quantum PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_audio_large_quantum COMMAND flashvm_frontend_audio_large_quantum)
  set_tests_properties(flashvm_frontend_audio_large_quantum PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 10)
endif()

# Capture actual accepted SDL PCM, preserving source amplitude and StopSounds evidence in both modes.
if(FVM_BUILD_TESTS AND FVM_DESKTOP_WINDOW_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_test(NAME flashvm_player_audio_trace COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_trace.py $<TARGET_FILE:flashvm_player> "${FVM_PLAYER_FIXTURES}/animation_audio")
  set_tests_properties(flashvm_player_audio_trace PROPERTIES TIMEOUT 90)
endif()

# Exercise endian conversion, bounded recording and file errors without an audio endpoint or window.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_executable(flashvm_frontend_audio_trace_storage tests/audio_trace_storage.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_audio_trace_storage PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_audio_trace_storage PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_audio_trace_storage PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_audio_trace_storage PRIVATE -UNDEBUG)
  endif()
  # FindPython3 starts at CMake 3.12; retain standalone 3.10 builds.
  if(CMAKE_VERSION VERSION_LESS "3.12")
    find_package(PythonInterp 3 REQUIRED)
    set(Python3_EXECUTABLE "${PYTHON_EXECUTABLE}")
    set(Python3_Interpreter_FOUND "${PYTHONINTERP_FOUND}")
  else()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
  endif()
  add_test(NAME flashvm_frontend_audio_trace_storage COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_trace_storage.py $<TARGET_FILE:flashvm_frontend_audio_trace_storage>)
  set_tests_properties(flashvm_frontend_audio_trace_storage PROPERTIES TIMEOUT 10)
endif()

# Optional independent MPEG oracle inspects PCM actually accepted by the real SDL queue.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_test(NAME flashvm_frontend_mp3_events COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/mp3_events.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_frontend_mp3_events PROPERTIES TIMEOUT 90 SKIP_RETURN_CODE 77)
  add_test(NAME flashvm_frontend_mp3_streams COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/mp3_streams.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_frontend_mp3_streams PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77)
  add_test(NAME flashvm_frontend_free_mp3_audio COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/free_mp3_audio.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_frontend_free_mp3_audio PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77)
  add_test(NAME flashvm_frontend_crc_mp3_audio COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/crc_mp3_audio.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_frontend_crc_mp3_audio PROPERTIES TIMEOUT 180 SKIP_RETURN_CODE 77)
endif()

# Real SDL renderer fixtures remain explicit host tests, never foreign/device certification.
if(FVM_BUILD_TESTS AND NOT ANDROID)
  foreach(fixture retained_frame lifecycle wheel cursor cursor_shape event_budget sdl_ownership)
  add_executable(flashvm_frontend_${fixture} tests/${fixture}.c)
  target_link_libraries(flashvm_frontend_${fixture} PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_${fixture} PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_${fixture} PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_${fixture} PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_${fixture} COMMAND flashvm_frontend_${fixture})
  set_tests_properties(flashvm_frontend_${fixture} PROPERTIES TIMEOUT 10)
  endforeach()
  # EN: Use GNU-compatible link wrappers only in the native Linux GLES test.
  # RU: Перехватывать вызовы линкером GNU только в нативном тесте GLES на Linux.
  if(FVM_ENABLE_STAGE3D_GLES AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING
      AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_executable(flashvm_frontend_retained_gles tests/retained_gles.cpp common/sdl_window.c)
    target_link_libraries(flashvm_frontend_retained_gles PRIVATE flashvm SDL2::SDL2)
    set_target_properties(flashvm_frontend_retained_gles PROPERTIES
      C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF
      CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF
      LINK_FLAGS "-Wl,--wrap=SDL_RenderPresent -Wl,--wrap=SDL_UpdateTexture")
    add_test(NAME flashvm_frontend_retained_gles COMMAND flashvm_frontend_retained_gles)
    set_tests_properties(flashvm_frontend_retained_gles PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77
      ENVIRONMENT "SDL_VIDEODRIVER=offscreen;EGL_PLATFORM=surfaceless;SDL_RENDER_DRIVER=opengles2")
  endif()
  # EN: Video backend capability may be absent on headless runners.
  # RU: Видеобэкенд может отсутствовать на headless runner.
  set_tests_properties(flashvm_frontend_cursor_shape PROPERTIES SKIP_RETURN_CODE 77)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_tail_stream_capture ${frontend_os}/main.c common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c
    common/options.c tests/tail_stream_capture.c)
  target_link_libraries(flashvm_frontend_tail_stream_capture PRIVATE flashvm SDL2::SDL2)
  if(WIN32)
    target_link_libraries(flashvm_frontend_tail_stream_capture PRIVATE shell32)
  endif()
  set_target_properties(flashvm_frontend_tail_stream_capture PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_capture_tail_stream COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/tail_stream.py $<TARGET_FILE:flashvm_frontend_tail_stream_capture>)
  set_tests_properties(flashvm_capture_tail_stream PROPERTIES TIMEOUT 15)
  add_executable(flashvm_frontend_tail_capture ${frontend_os}/main.c common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c
    common/options.c tests/tail_capture.c)
  target_link_libraries(flashvm_frontend_tail_capture PRIVATE flashvm SDL2::SDL2)
  if(WIN32)
    target_link_libraries(flashvm_frontend_tail_capture PRIVATE shell32)
  endif()
  set_target_properties(flashvm_frontend_tail_capture PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_capture_tail_pause_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/tail_pause.py $<TARGET_FILE:flashvm_frontend_tail_capture> --${mode})
    set_tests_properties(flashvm_capture_tail_pause_${mode} PROPERTIES TIMEOUT 20)
  endforeach()
  set_tests_properties(flashvm_capture_tail_pause_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_wheel_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/wheel_player.py $<TARGET_FILE:flashvm_frontend_clip_player> --${mode})
    set_tests_properties(flashvm_player_wheel_${mode} PROPERTIES TIMEOUT 30)
  endforeach()
  set_tests_properties(flashvm_player_wheel_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Backlogged real SDL queues must still deliver ordered input to actual SWF callbacks.
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_event_storm_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/wheel_player.py $<TARGET_FILE:flashvm_frontend_clip_player> --${mode} storm)
    set_tests_properties(flashvm_player_event_storm_${mode} PROPERTIES TIMEOUT 30)
  endforeach()
  set_tests_properties(flashvm_player_event_storm_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_legacy_cursor_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/legacy_cursor.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_player_legacy_cursor_${mode} PROPERTIES TIMEOUT 30)
  endforeach()
  set_tests_properties(flashvm_player_legacy_cursor_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_player_stream_adpcm COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_adpcm.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_player_stream_adpcm PROPERTIES TIMEOUT 90)
  add_test(NAME flashvm_player_stream_adpcm_inferred COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_adpcm_inferred.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_player_stream_adpcm_inferred PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
  add_test(NAME flashvm_player_stream_segments COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_segments.py $<TARGET_FILE:flashvm_player> "${FVM_PLAYER_FIXTURES}/pcm_stream")
  set_tests_properties(flashvm_player_stream_segments PROPERTIES TIMEOUT 30)
  add_test(NAME flashvm_player_stream_audio COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_audio.py $<TARGET_FILE:flashvm_player> "${FVM_PLAYER_FIXTURES}/pcm_stream")
  set_tests_properties(flashvm_player_stream_audio PROPERTIES TIMEOUT 30)
  if(FVM_ENABLE_SDL_AUDIO AND FVM_SWF9_FIXTURES)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_sound_spectrum_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/sound_spectrum.py $<TARGET_FILE:flashvm_player> --${mode}
        "${FVM_SWF9_FIXTURES}/Player9SpectrumDesktop-false.swf")
      set_tests_properties(flashvm_player_sound_spectrum_${mode} PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_stream_preflight_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_preflight.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_player_stream_preflight_${mode} PROPERTIES TIMEOUT 30)
  endforeach()
  set_tests_properties(flashvm_player_stream_preflight_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_test(NAME flashvm_player_linked_sound COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/linked_sound.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_player_linked_sound PROPERTIES TIMEOUT 25)
  add_test(NAME flashvm_player_child_stream_audio COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/child_stream_audio.py $<TARGET_FILE:flashvm_player>)
  set_tests_properties(flashvm_player_child_stream_audio PROPERTIES TIMEOUT 30)
  foreach(codec adpcm mp3)
    add_test(NAME flashvm_player_child_stream_${codec} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/child_stream_codecs.py $<TARGET_FILE:flashvm_player> ${codec})
    set_tests_properties(flashvm_player_child_stream_${codec} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
  endforeach()
  if(FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP)
    add_test(NAME flashvm_player_external_mp3 COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/external_mp3.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_external_mp3 PROPERTIES TIMEOUT 25 SKIP_RETURN_CODE 77)
  endif()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_input_reader tests/input_reader.c common/transfer.c common/frame.c common/playback.c common/playback_mailbox.c common/options.c
    common/sdl_window.c common/audio.c common/audio_trace.c common/local_shared.c)
  target_link_libraries(flashvm_frontend_input_reader PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_input_reader PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_input_reader PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_input_reader PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_input_reader COMMAND flashvm_frontend_input_reader)
  set_tests_properties(flashvm_frontend_input_reader PROPERTIES TIMEOUT 10)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_options_locale tests/options_locale.c)
  target_include_directories(flashvm_frontend_options_locale PRIVATE ../include)
  set_target_properties(flashvm_frontend_options_locale PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_options_locale PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_options_locale PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_options_locale COMMAND flashvm_frontend_options_locale)
endif()

# Real collector safe points between slow frames; no native-window acceptance claim.
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_event_gc ${frontend_os}/main.c tests/event_gc.c common/transfer.c common/frame.c common/playback.c common/playback_mailbox.c
    common/options.c common/audio.c common/audio_trace.c common/local_shared.c)
  target_link_libraries(flashvm_frontend_event_gc PRIVATE flashvm SDL2::SDL2)
  if(WIN32)
    target_link_libraries(flashvm_frontend_event_gc PRIVATE shell32)
  endif()
  set_target_properties(flashvm_frontend_event_gc PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_event_gc_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/event_gc.py $<TARGET_FILE:flashvm_frontend_event_gc> --${mode})
    set_tests_properties(flashvm_player_event_gc_${mode} PROPERTIES TIMEOUT 20)
  endforeach()
  set_tests_properties(flashvm_player_event_gc_jit PROPERTIES SKIP_RETURN_CODE 77)
endif()

# C++ IDE consumers must link the C player boundary without initializing a device.
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_build_info tests/build_info.cpp common/player.c common/local_shared.c common/frame.c common/playback.c common/playback_mailbox.c common/transfer.c
    common/options.c common/sdl_window.c common/audio.c common/audio_trace.c)
  target_link_libraries(flashvm_frontend_build_info PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_build_info PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_build_info COMMAND flashvm_frontend_build_info)
  set_tests_properties(flashvm_frontend_build_info PROPERTIES TIMEOUT 10
    ENVIRONMENT "SDL_VIDEODRIVER=flashvm-no-video-driver;SDL_AUDIODRIVER=flashvm-no-audio-driver")
endif()

# Structured configuration has the same C89 linkage whether called by CLI or an IDE.
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_configuration tests/configuration.c common/options.c)
  target_include_directories(flashvm_frontend_configuration PRIVATE ../include)
  set_target_properties(flashvm_frontend_configuration PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_configuration PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_configuration PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_configuration COMMAND flashvm_frontend_configuration)
endif()

# The executable example uses direct configuration, never the command-line parser.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_configured_host ../examples/player/configured_host/main.c)
  target_link_libraries(flashvm_example_configured_host PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_configured_host PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(FVM_BUILD_TESTS)
    add_test(NAME flashvm_example_configured_host COMMAND flashvm_example_configured_host
      ${FVM_PLAYER_FIXTURES}/muted_stream/muted-stream.swf)
    set_tests_properties(flashvm_example_configured_host PROPERTIES TIMEOUT 15
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIODRIVER=flashvm-no-audio-driver")
  endif()
endif()

# Exact binary buffers are tested through actual VM import and SDL presentation.
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_memory_movie tests/memory_movie.c)
  target_link_libraries(flashvm_frontend_memory_movie PRIVATE flashvm_player_host)
  if(FVM_ENABLE_SDL_AUDIO)
    target_compile_definitions(flashvm_frontend_memory_movie PRIVATE FVM_TEST_PCM_QUEUE=1)
  endif()
  set_target_properties(flashvm_frontend_memory_movie PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_memory_movie PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_memory_movie PRIVATE -UNDEBUG)
  endif()
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_memory_${mode} COMMAND flashvm_frontend_memory_movie --${mode})
    set_tests_properties(flashvm_player_memory_${mode} PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  endforeach()
endif()
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_embedded_movie ../examples/player/embedded_movie/main.c)
  target_link_libraries(flashvm_example_embedded_movie PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_embedded_movie PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(FVM_BUILD_TESTS)
    add_test(NAME flashvm_example_embedded_movie COMMAND flashvm_example_embedded_movie)
    set_tests_properties(flashvm_example_embedded_movie PROPERTIES TIMEOUT 15
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  endif()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_source_movie tests/source_movie.c)
  target_link_libraries(flashvm_frontend_source_movie PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_source_movie PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(flashvm_frontend_source_movie PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_source_movie PRIVATE -UNDEBUG)
  endif()
  foreach(mode interpreter jit)
    add_test(NAME flashvm_player_source_${mode} COMMAND flashvm_frontend_source_movie --${mode})
    set_tests_properties(flashvm_player_source_${mode} PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  endforeach()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_http_cross_domain_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/http_cross_domain.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_http_cross_domain_${mode} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_player_http_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/http_player.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_player_http_${mode} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
  endforeach()
endif()

# A real resource DLL/.so embeds the SWF and is consumed by a separate ordinary C host.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_library(flashvm_example_embedded_module ${player_host_type} ../examples/player/embedded_movie/module.c)
  target_compile_definitions(flashvm_example_embedded_module PRIVATE EXAMPLE_EMBEDDED_BUILD)
  if(NOT FVM_PLAYER_HOST_SHARED)
    target_compile_definitions(flashvm_example_embedded_module PUBLIC EXAMPLE_EMBEDDED_STATIC)
  endif()
  target_link_libraries(flashvm_example_embedded_module PUBLIC flashvm_player_host)
  add_executable(flashvm_example_module_host ../examples/player/embedded_movie/module_host.c)
  target_link_libraries(flashvm_example_module_host PRIVATE flashvm_example_embedded_module)
  if(FVM_BUILD_TESTS)
    add_test(NAME flashvm_example_module_host COMMAND flashvm_example_module_host)
    set_tests_properties(flashvm_example_module_host PROPERTIES TIMEOUT 15
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  endif()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_memory_origin tests/memory_origin.c common/transfer.c common/frame.c common/playback.c common/playback_mailbox.c common/options.c
    common/sdl_window.c common/audio.c common/audio_trace.c common/local_shared.c)
  target_link_libraries(flashvm_frontend_memory_origin PRIVATE flashvm SDL2::SDL2)
  set_target_properties(flashvm_frontend_memory_origin PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_player_child_loading_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/child_loading.py $<TARGET_FILE:flashvm_player>
        $<TARGET_FILE:flashvm_frontend_memory_origin> --${mode})
      set_tests_properties(flashvm_player_child_loading_${mode} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
endif()

if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_loading ../examples/player/loading/main.c)
  target_link_libraries(flashvm_example_loading PRIVATE flashvm_player_host)
  if(FVM_BUILD_TESTS)
    add_test(NAME flashvm_example_loading COMMAND flashvm_example_loading
      ${FVM_PLAYER_FIXTURES}/loading/embedded.swf)
    set_tests_properties(flashvm_example_loading PROPERTIES TIMEOUT 15
      ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  endif()
endif()


if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_shutdown tests/shutdown.c)
  target_link_libraries(flashvm_frontend_shutdown PRIVATE flashvm_player_host)
  if(MSVC)
    target_compile_options(flashvm_frontend_shutdown PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_frontend_shutdown PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_frontend_shutdown COMMAND flashvm_frontend_shutdown)
  set_tests_properties(flashvm_frontend_shutdown PROPERTIES TIMEOUT 10)
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_host_abi tests/host_abi.cpp)
  target_link_libraries(flashvm_frontend_host_abi PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_host_abi PROPERTIES CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_host_abi COMMAND flashvm_frontend_host_abi)
  set_tests_properties(flashvm_frontend_host_abi PROPERTIES TIMEOUT 10)
endif()

# Transport-only tests have no dependency on VM execution or SDL initialization.
if(FVM_PLAYER_SOCKET_HTTP AND FVM_BUILD_TESTS)
  add_executable(flashvm_socket_url tests/socket_url.c common/socket_url.c)
  target_include_directories(flashvm_socket_url PRIVATE common ../include)
  add_executable(flashvm_socket_client tests/socket_client.c)
  target_link_libraries(flashvm_socket_client PRIVATE flashvm_socket_transport)
  if(MSVC)
    target_compile_options(flashvm_socket_url PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_socket_url PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_socket_url COMMAND flashvm_socket_url)
  if(NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
    add_test(NAME flashvm_socket_http COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/socket_http.py $<TARGET_FILE:flashvm_socket_client>)
    set_tests_properties(flashvm_socket_http PROPERTIES TIMEOUT 30)
  endif()
endif()

if(FVM_PLAYER_SOCKET_HTTP AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_socket_loading ../examples/player/socket_loading/main.c)
  target_link_libraries(flashvm_example_socket_loading PRIVATE flashvm_player_host)
endif()

if(FVM_PLAYER_SOCKET_TLS AND FVM_BUILD_TESTS AND FVM_BUILD_EXAMPLES AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  find_program(FVM_OPENSSL_PROGRAM openssl)
  if(FVM_OPENSSL_PROGRAM)
    add_test(NAME flashvm_socket_tls COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/socket_tls.py $<TARGET_FILE:flashvm_socket_client>
      $<TARGET_FILE:flashvm_player> $<TARGET_FILE:flashvm_example_socket_loading> ${FVM_OPENSSL_PROGRAM} $<TARGET_FILE:flashvm_cancel_client>)
    set_tests_properties(flashvm_socket_tls PROPERTIES TIMEOUT 60)
  endif()
endif()



if(FVM_PLAYER_SOCKET_HTTP AND FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_cancel_client tests/cancel_client.c)
  target_link_libraries(flashvm_cancel_client PRIVATE flashvm_socket_transport SDL2::SDL2)
  if(NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_cancel_http COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/cancel_http.py $<TARGET_FILE:flashvm_cancel_client>)
    set_tests_properties(flashvm_cancel_http PROPERTIES TIMEOUT 15)
  endif()
endif()

if(FVM_PLAYER_HTTP AND FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_cancel_curl_client tests/cancel_client.c)
  target_link_libraries(flashvm_cancel_curl_client PRIVATE flashvm_http_transport SDL2::SDL2)
  if(NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_cancel_curl COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/cancel_http.py $<TARGET_FILE:flashvm_cancel_curl_client>)
    set_tests_properties(flashvm_cancel_curl PROPERTIES TIMEOUT 15)
  endif()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_transfer_tests tests/transfer.c)
  target_link_libraries(flashvm_transfer_tests PRIVATE flashvm_player_host)
  if(MSVC)
    target_compile_options(flashvm_transfer_tests PRIVATE /UNDEBUG)
  else()
    target_compile_options(flashvm_transfer_tests PRIVATE -UNDEBUG)
  endif()
  add_test(NAME flashvm_transfer_tests COMMAND flashvm_transfer_tests)
  set_tests_properties(flashvm_transfer_tests PROPERTIES TIMEOUT 20)
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_background_close tests/background_close.c)
  target_link_libraries(flashvm_background_close PRIVATE flashvm_player_host)
  if(NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_background_close COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/background_close.py $<TARGET_FILE:flashvm_background_close>
      $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_background_close PROPERTIES TIMEOUT 15 SKIP_RETURN_CODE 77)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_background_http_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/http_player.py $<TARGET_FILE:flashvm_player> --${mode} --background-loads)
      add_test(NAME flashvm_background_child_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/child_loading.py $<TARGET_FILE:flashvm_player>
        $<TARGET_FILE:flashvm_frontend_memory_origin> --${mode} --background-loads)
      set_tests_properties(flashvm_background_http_${mode} flashvm_background_child_${mode}
        PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_background_loading ../examples/player/background_loading/main.c)
  target_link_libraries(flashvm_example_background_loading PRIVATE flashvm_player_host)
  if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_example_background_loading COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/background_example.py $<TARGET_FILE:flashvm_example_background_loading>)
    set_tests_properties(flashvm_example_background_loading PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
  endif()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_netconnection_http_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/netconnection_http.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_netconnection_http_${mode} PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_progressive_flv_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/progressive_flv.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_progressive_flv_${mode} PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_netstream_av_sync_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/netstream_av_sync.py --player $<TARGET_FILE:flashvm_player> --mode ${mode})
    set_tests_properties(flashvm_netstream_av_sync_${mode} PROPERTIES TIMEOUT 28 SKIP_RETURN_CODE 77)
    foreach(swf_version 7 8)
      foreach(scenario complete short seek early-seek rewind rewind-ready play-seek stall)
        set(netstream_test flashvm_netstream_${swf_version}_${scenario}_${mode})
        add_test(NAME ${netstream_test} COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/netstream_reference.py ${swf_version} ${scenario} --check --flashvm
          --command $<TARGET_FILE:flashvm_player> --${mode} --async-loads --loads 3 --fps 24 --frames 200 --mute)
        set_tests_properties(${netstream_test} PROPERTIES TIMEOUT 27 SKIP_RETURN_CODE 77)
      endforeach()
    endforeach()
    add_test(NAME flashvm_async_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/async_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_async_loading_${mode} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
    if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE)
      set_property(TEST flashvm_async_loading_${mode} APPEND PROPERTY ENVIRONMENT
        "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
    endif()
  endforeach()
endif()

if(FVM_PLAYER_SOCKET_TLS AND FVM_OPENSSL_PROGRAM AND FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_async_tls_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/async_loading.py $<TARGET_FILE:flashvm_player> --${mode} ${FVM_OPENSSL_PROGRAM})
    set_tests_properties(flashvm_async_tls_${mode} PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
    if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE)
      set_property(TEST flashvm_async_tls_${mode} APPEND PROPERTY ENVIRONMENT
        "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
    endif()
  endforeach()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_async_loading ../examples/player/async_loading/main.c)
  target_link_libraries(flashvm_example_async_loading PRIVATE flashvm_player_host)
  if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_example_async_loading COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/async_example.py $<TARGET_FILE:flashvm_example_async_loading>
      ${FVM_PLAYER_FIXTURES}/async_loading)
    set_tests_properties(flashvm_example_async_loading PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
  endif()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_load_monitor tests/load_monitor.c)
  target_link_libraries(flashvm_load_monitor PRIVATE flashvm_player_host)
  if(NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_load_monitor COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/load_monitor.py $<TARGET_FILE:flashvm_load_monitor>
      ${FVM_PLAYER_FIXTURES}/async_loading)
    set_tests_properties(flashvm_load_monitor PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_load_control_cli COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/load_control_cli.py $<TARGET_FILE:flashvm_player>
      ${FVM_PLAYER_FIXTURES}/async_loading)
    set_tests_properties(flashvm_load_control_cli PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
    if(FVM_PLAYER_SOCKET_TLS AND FVM_OPENSSL_PROGRAM)
      add_test(NAME flashvm_load_monitor_tls COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/load_monitor.py $<TARGET_FILE:flashvm_load_monitor>
        ${FVM_PLAYER_FIXTURES}/async_loading ${FVM_OPENSSL_PROGRAM})
      set_tests_properties(flashvm_load_monitor_tls PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    endif()
  endif()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_monitored_loading ../examples/player/monitored_loading/main.c)
  target_link_libraries(flashvm_example_monitored_loading PRIVATE flashvm_player_host)
  if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_example_monitored_loading COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/async_example.py $<TARGET_FILE:flashvm_example_monitored_loading>
      ${FVM_PLAYER_FIXTURES}/async_loading)
    set_tests_properties(flashvm_example_monitored_loading PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
  endif()
endif()

if((FVM_PLAYER_SOCKET_HTTP OR FVM_PLAYER_HTTP) AND FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_redirect_client tests/redirect_client.c)
  if(FVM_PLAYER_SOCKET_HTTP)
    target_link_libraries(flashvm_redirect_client PRIVATE flashvm_socket_transport)
  else()
    target_link_libraries(flashvm_redirect_client PRIVATE flashvm_http_transport)
  endif()
  if(NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_redirect_http COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/redirect_http.py $<TARGET_FILE:flashvm_redirect_client>)
    set_tests_properties(flashvm_redirect_http PROPERTIES TIMEOUT 25)
    if(FVM_OPENSSL_PROGRAM AND (FVM_PLAYER_SOCKET_TLS OR FVM_PLAYER_HTTP))
      add_test(NAME flashvm_redirect_tls COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/redirect_tls.py $<TARGET_FILE:flashvm_redirect_client>
        ${FVM_OPENSSL_PROGRAM})
      set_tests_properties(flashvm_redirect_tls PROPERTIES TIMEOUT 25 SKIP_RETURN_CODE 77)
    endif()
  endif()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_redirect_loading ../examples/player/redirect_loading/main.c)
  target_link_libraries(flashvm_example_redirect_loading PRIVATE flashvm_player_host)
  if(FVM_BUILD_TESTS)
    add_executable(flashvm_network_source tests/network_source.c)
    target_link_libraries(flashvm_network_source PRIVATE flashvm_player_host)
    if(NOT CMAKE_CROSSCOMPILING)
      add_test(NAME flashvm_redirect_player COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/redirect_player.py $<TARGET_FILE:flashvm_player>
        $<TARGET_FILE:flashvm_network_source> $<TARGET_FILE:flashvm_example_redirect_loading>
        ${PROJECT_SOURCE_DIR}/examples/player/redirect_loading)
      set_tests_properties(flashvm_redirect_player PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
      if((FVM_PLAYER_SOCKET_TLS OR FVM_PLAYER_HTTP) AND FVM_OPENSSL_PROGRAM)
        add_test(NAME flashvm_redirect_player_tls COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_CURRENT_SOURCE_DIR}/tests/redirect_player.py $<TARGET_FILE:flashvm_player>
          $<TARGET_FILE:flashvm_network_source> $<TARGET_FILE:flashvm_example_redirect_loading>
          ${PROJECT_SOURCE_DIR}/examples/player/redirect_loading ${FVM_OPENSSL_PROGRAM})
        set_tests_properties(flashvm_redirect_player_tls PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
      endif()
    endif()
  endif()
endif()

# Native shared tests also run where sandboxed /proc prevents the loader's $ORIGIN discovery.
# Keep production RPATH relocatable; supply only the build-tree test environment here.
if(FVM_PLAYER_HOST_SHARED AND FVM_BUILD_TESTS AND UNIX AND NOT APPLE AND NOT CMAKE_CROSSCOMPILING)
  get_property(player_host_tests DIRECTORY PROPERTY TESTS)
  foreach(host_test ${player_host_tests})
    set_property(TEST ${host_test} APPEND PROPERTY ENVIRONMENT
      "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
  endforeach()
endif()

# Script unloading is transport-independent; the fixture additionally probes an available worker.
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_unload_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/unload_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_unload_loading_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE)
      set_property(TEST flashvm_unload_loading_${mode} APPEND PROPERTY ENVIRONMENT
        "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
    endif()
  endforeach()
endif()

if((FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_unload_loading ../examples/player/unload_loading/main.c)
  target_link_libraries(flashvm_example_unload_loading PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_unload_loading PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    add_test(NAME flashvm_example_unload_loading COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/unload_example.py $<TARGET_FILE:flashvm_example_unload_loading>
      ${FVM_PLAYER_FIXTURES}/unload_loading)
    set_tests_properties(flashvm_example_unload_loading PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
  endif()
endif()

# Root unload fixtures exercise real callbacks and optional dummy-device PCM ownership.
if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_root_unload_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/root_unload.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_root_unload_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
  endforeach()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_numbered_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/numbered_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_numbered_loading_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_legacy_form_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/legacy_form_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_legacy_form_loading_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
  endforeach()
endif()

if(FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_object_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/object_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_object_loading_${mode} PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_data_object_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/data_object_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_data_object_loading_${mode} PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_data_post_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/data_post.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_data_post_${mode} PROPERTIES TIMEOUT 50 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_shared_object_storage_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/shared_object_storage.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_shared_object_storage_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_movie_loader_class_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/movie_loader_class.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_movie_loader_class_${mode} PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
  endforeach()
endif()

if((FVM_PLAYER_SOCKET_TLS OR FVM_PLAYER_HTTP) AND FVM_OPENSSL_PROGRAM AND FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_root_unload_tls_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/root_unload.py $<TARGET_FILE:flashvm_player> --${mode} ${FVM_OPENSSL_PROGRAM})
    set_tests_properties(flashvm_root_unload_tls_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
  endforeach()
endif()

# New subprocess fixtures must locate the same private shared host as earlier player tests.
if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    foreach(family root_unload root_unload_tls numbered_loading legacy_form_loading object_loading data_object_loading data_post movie_loader_class shared_object_storage)
      if(TEST flashvm_${family}_${mode})
        set_property(TEST flashvm_${family}_${mode} APPEND PROPERTY ENVIRONMENT
          "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
      endif()
    endforeach()
  endforeach()
endif()

if(TARGET flashvm_example_unload_loading AND FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_numbered_loading COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/numbered_example.py $<TARGET_FILE:flashvm_example_unload_loading>
    ${FVM_PLAYER_FIXTURES}/unload_loading)
  set_tests_properties(flashvm_example_numbered_loading PROPERTIES TIMEOUT 20 SKIP_RETURN_CODE 77)
endif()

if(FVM_ENABLE_IMAGE_CODECS AND FVM_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_image_loading_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/image_loading.py $<TARGET_FILE:flashvm_player> --${mode})
    set_tests_properties(flashvm_image_loading_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    if((FVM_PLAYER_SOCKET_TLS OR FVM_PLAYER_HTTP) AND FVM_OPENSSL_PROGRAM)
      add_test(NAME flashvm_image_loading_tls_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/image_loading.py $<TARGET_FILE:flashvm_player> --${mode} ${FVM_OPENSSL_PROGRAM})
      set_tests_properties(flashvm_image_loading_tls_${mode} PROPERTIES TIMEOUT 50 SKIP_RETURN_CODE 77)
    endif()
    if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE)
      foreach(family image_loading image_loading_tls)
        if(TEST flashvm_${family}_${mode})
          set_property(TEST flashvm_${family}_${mode} APPEND PROPERTY ENVIRONMENT
            "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
        endif()
      endforeach()
    endif()
  endforeach()
endif()

if(FVM_ENABLE_IMAGE_CODECS AND (FVM_PLAYER_HTTP OR FVM_PLAYER_SOCKET_HTTP) AND FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_image_loading ../examples/player/image_loading/main.c)
  target_link_libraries(flashvm_example_image_loading PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_image_loading PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
endif()

if(TARGET flashvm_example_image_loading AND FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_image_loading COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/image_example.py $<TARGET_FILE:flashvm_example_image_loading>
    ${FVM_PLAYER_FIXTURES}/image_loading)
  set_tests_properties(flashvm_example_image_loading PROPERTIES TIMEOUT 25 SKIP_RETURN_CODE 77)
endif()

if(TARGET flashvm_frontend_playback_control AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  foreach(mode interpreter jit)
    add_test(NAME flashvm_playback_control_${mode} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/playback_control.py $<TARGET_FILE:flashvm_frontend_playback_control> --${mode})
    set_tests_properties(flashvm_playback_control_${mode} PROPERTIES TIMEOUT 35 SKIP_RETURN_CODE 77)
    if(FVM_PLAYER_HOST_SHARED AND UNIX AND NOT APPLE)
      set_property(TEST flashvm_playback_control_${mode} APPEND PROPERTY ENVIRONMENT
        "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
    endif()
  endforeach()
endif()

# Independent C89 playback-control tutorial; local/embedded modes need no HTTP or image codec.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_playback_control ../examples/player/playback_control/main.c)
  target_link_libraries(flashvm_example_playback_control PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_playback_control PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
endif()
if(TARGET flashvm_example_playback_control AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_playback_control COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/playback_example.py $<TARGET_FILE:flashvm_example_playback_control>
    ${FVM_PLAYER_FIXTURES}/playback_control)
  set_tests_properties(flashvm_example_playback_control PROPERTIES TIMEOUT 25)
  if(UNIX AND NOT APPLE)
    set_property(TEST flashvm_example_playback_control APPEND PROPERTY ENVIRONMENT
      "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
  endif()
endif()

# Native mailbox tests intentionally start no VM/window/audio or resource-transfer job.
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_playback_mailbox tests/playback_mailbox.c)
  target_link_libraries(flashvm_frontend_playback_mailbox PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_playback_mailbox PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_playback_mailbox COMMAND flashvm_frontend_playback_mailbox)
  set_tests_properties(flashvm_frontend_playback_mailbox PROPERTIES TIMEOUT 30)
  if(UNIX AND NOT APPLE)
    set_property(TEST flashvm_frontend_playback_mailbox APPEND PROPERTY ENVIRONMENT
      "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
  endif()
endif()
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_playback_mailbox_allocation tests/playback_mailbox_allocation.c)
  target_include_directories(flashvm_frontend_playback_mailbox_allocation PRIVATE ${PROJECT_SOURCE_DIR}/include)
  target_link_libraries(flashvm_frontend_playback_mailbox_allocation PRIVATE SDL2::SDL2)
  set_target_properties(flashvm_frontend_playback_mailbox_allocation PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_playback_mailbox_allocation COMMAND flashvm_frontend_playback_mailbox_allocation)
endif()
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_playback_mailbox_player tests/playback_mailbox_player.c)
  target_link_libraries(flashvm_frontend_playback_mailbox_player PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_playback_mailbox_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_playback_mailbox_player_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/playback_mailbox_player.py
        $<TARGET_FILE:flashvm_frontend_playback_mailbox_player> --${mode})
      set_tests_properties(flashvm_playback_mailbox_player_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
      if(UNIX AND NOT APPLE)
        set_property(TEST flashvm_playback_mailbox_player_${mode} APPEND PROPERTY ENVIRONMENT
          "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
      endif()
    endforeach()
  endif()
endif()

# Native thread adapter is confined to this tutorial; mailbox clients may use their own OS threads.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_playback_mailbox ../examples/player/playback_mailbox/main.c)
  target_link_libraries(flashvm_example_playback_mailbox PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_playback_mailbox PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
endif()
if(TARGET flashvm_example_playback_mailbox AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_playback_mailbox COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/playback_mailbox_example.py $<TARGET_FILE:flashvm_example_playback_mailbox>
    ${FVM_PLAYER_FIXTURES}/playback_mailbox)
  set_tests_properties(flashvm_example_playback_mailbox PROPERTIES TIMEOUT 25)
  if(UNIX AND NOT APPLE)
    set_property(TEST flashvm_example_playback_mailbox APPEND PROPERTY ENVIRONMENT
      "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
  endif()
endif()

# Pure C89 frame-copy geometry validation needs neither VM nor SDL initialization.
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_frame_copy tests/frame_copy.c common/frame.c)
  target_include_directories(flashvm_frontend_frame_copy PRIVATE ${PROJECT_SOURCE_DIR}/include)
  set_target_properties(flashvm_frontend_frame_copy PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_frame_copy COMMAND flashvm_frontend_frame_copy)
endif()
if(FVM_BUILD_TESTS AND NOT ANDROID)
  add_executable(flashvm_frontend_frame_capture tests/frame_capture.c)
  target_link_libraries(flashvm_frontend_frame_capture PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_frame_capture PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_frame_capture_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_capture.py $<TARGET_FILE:flashvm_frontend_frame_capture> --${mode})
      set_tests_properties(flashvm_frame_capture_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
      if(UNIX AND NOT APPLE)
        set_property(TEST flashvm_frame_capture_${mode} APPEND PROPERTY ENVIRONMENT
          "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
      endif()
    endforeach()
  endif()
endif()

# EN: StageVideo CPU capability must be visible from a real desktop guest.
# RU: Возможность CPU StageVideo должна быть видна реальному гостю desktop.
if(FVM_BUILD_TESTS AND TARGET flashvm_player AND FVM_RUFFLE_ASC_ROOT AND
   Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  add_test(NAME flashvm_stage_video_desktop_host COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stage_video_host_movie.py
    --player $<TARGET_FILE:flashvm_player> --ruffle "${FVM_RUFFLE_ASC_ROOT}"
    --source "${PROJECT_SOURCE_DIR}/examples/actionscript/swf11_stage_video_objects/StageVideoPlayerMovie.as")
  set_tests_properties(flashvm_stage_video_desktop_host PROPERTIES TIMEOUT 300)
endif()

# Pixel observer tutorial keeps file encoding outside the player/VM implementation.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_frame_capture ../examples/player/frame_capture/main.c)
  target_link_libraries(flashvm_example_frame_capture PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_frame_capture PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
endif()
if(TARGET flashvm_example_frame_capture AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_frame_capture COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_example.py $<TARGET_FILE:flashvm_example_frame_capture>
    ${FVM_PLAYER_FIXTURES}/frame_capture)
  set_tests_properties(flashvm_example_frame_capture PROPERTIES TIMEOUT 30)
  if(UNIX AND NOT APPLE)
    set_property(TEST flashvm_example_frame_capture APPEND PROPERTY ENVIRONMENT
      "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:flashvm_player_host>:$ENV{LD_LIBRARY_PATH}")
  endif()
endif()

# Timer-only adapter must work with an unavailable native video backend.
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_offscreen_window tests/offscreen_window.c)
  target_link_libraries(flashvm_frontend_offscreen_window PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_offscreen_window PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_frontend_offscreen_window COMMAND flashvm_frontend_offscreen_window)
  set_tests_properties(flashvm_frontend_offscreen_window PROPERTIES TIMEOUT 15)
endif()

# Share real raster oracles, but force an invalid video driver for windowless runs.
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_offscreen_capture tests/frame_capture.c)
  target_compile_definitions(flashvm_frontend_offscreen_capture PRIVATE FVM_TEST_OFFSCREEN)
  target_link_libraries(flashvm_frontend_offscreen_capture PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_offscreen_capture PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(Python3_Interpreter_FOUND)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_offscreen_capture_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_capture.py $<TARGET_FILE:flashvm_frontend_offscreen_capture> --${mode} --offscreen)
      set_tests_properties(flashvm_offscreen_capture_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
endif()

# The same tutorial compares every output pixel with a deliberately unusable video driver.
if(TARGET flashvm_example_frame_capture AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_example_offscreen_capture COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_example.py $<TARGET_FILE:flashvm_example_frame_capture>
    ${FVM_PLAYER_FIXTURES}/frame_capture --offscreen)
  set_tests_properties(flashvm_example_offscreen_capture PROPERTIES TIMEOUT 30)
endif()

# Real SWF capture/control policy marshalled through resource S-records and the owner adapter.
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_resource_player tests/frame_capture.c)
  target_compile_definitions(flashvm_frontend_resource_player PRIVATE FVM_TEST_RESOURCE_CONTROL FVM_TEST_OFFSCREEN)
  target_link_libraries(flashvm_frontend_resource_player PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_resource_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(Python3_Interpreter_FOUND)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_resource_player_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_capture.py $<TARGET_FILE:flashvm_frontend_resource_player> --${mode} --offscreen --resource)
      set_tests_properties(flashvm_resource_player_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
endif()
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_resource_control tests/resource_control.c)
  target_link_libraries(flashvm_frontend_resource_control PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_resource_control PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_resource_control_contract COMMAND flashvm_frontend_resource_control)
endif()
if(TARGET flashvm_example_frame_capture AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_resource_capture_example COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_example.py $<TARGET_FILE:flashvm_example_frame_capture>
    ${FVM_PLAYER_FIXTURES}/frame_capture --offscreen --resource-control)
  set_tests_properties(flashvm_resource_capture_example PROPERTIES TIMEOUT 30)
endif()

if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_resource_state tests/resource_state.c)
  target_link_libraries(flashvm_frontend_resource_state PRIVATE flashvm_srecord)
  set_target_properties(flashvm_frontend_resource_state PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_resource_state_contract COMMAND flashvm_frontend_resource_state)
endif()

# Actual offscreen player commands and two independent observations through standard 9P files.
if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_resource_9p_player tests/frame_capture.c tests/resource_9p_client.c)
  target_compile_definitions(flashvm_frontend_resource_9p_player PRIVATE FVM_TEST_RESOURCE_CONTROL FVM_TEST_RESOURCE_9P FVM_TEST_OFFSCREEN)
  target_link_libraries(flashvm_frontend_resource_9p_player PRIVATE flashvm_player_host)
  set_target_properties(flashvm_frontend_resource_9p_player PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  if(Python3_Interpreter_FOUND)
    foreach(mode interpreter jit)
      add_test(NAME flashvm_resource_9p_player_${mode} COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_capture.py $<TARGET_FILE:flashvm_frontend_resource_9p_player> --${mode} --offscreen --resource)
      set_tests_properties(flashvm_resource_9p_player_${mode} PROPERTIES TIMEOUT 40 SKIP_RETURN_CODE 77)
    endforeach()
  endif()
endif()

if(FVM_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  add_executable(flashvm_frontend_resource_frame tests/resource_frame.c common/frame.c)
  target_link_libraries(flashvm_frontend_resource_frame PRIVATE flashvm_srecord)
  set_target_properties(flashvm_frontend_resource_frame PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
  add_test(NAME flashvm_resource_frame_contract COMMAND flashvm_frontend_resource_frame)
endif()
if(TARGET flashvm_example_frame_capture AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_resource_frames_example COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_example.py $<TARGET_FILE:flashvm_example_frame_capture>
    ${FVM_PLAYER_FIXTURES}/frame_capture --offscreen --resource-frames)
  set_tests_properties(flashvm_resource_frames_example PROPERTIES TIMEOUT 30)
endif()
if(FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  # Direct objects preserve automatic C-symbol exports in Windows oracle DLLs as well.
  add_library(flashvm_resource_frame_oracle SHARED common/resource_frame.c common/frame.c
    ../src/protocol/srecord.c ../src/protocol/sunified.c ../src/protocol/order/prefix.c ../src/protocol/rdispatch.c ../src/protocol/sslot.c
    ../src/protocol/scontrol.c ../src/protocol/smedia.c ../src/protocol/sadapt.c ../src/protocol/smeasure.c)
  target_include_directories(flashvm_resource_frame_oracle PRIVATE ${PROJECT_SOURCE_DIR}/include)
  set_target_properties(flashvm_resource_frame_oracle PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF WINDOWS_EXPORT_ALL_SYMBOLS ON)
  add_test(NAME flashvm_resource_frame_wire COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/resource_frame_wire.py $<TARGET_FILE:flashvm_resource_frame_oracle>)
  set_tests_properties(flashvm_resource_frame_wire PROPERTIES TIMEOUT 30)
endif()

# Actual retained pixels pass through negotiated bulk profiles in an independent C host.
if(FVM_BUILD_EXAMPLES AND NOT ANDROID)
  add_executable(flashvm_example_frame_parts ../examples/player/frame_parts/main.c)
  target_link_libraries(flashvm_example_frame_parts PRIVATE flashvm_player_host)
  set_target_properties(flashvm_example_frame_parts PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
endif()
if(TARGET flashvm_example_frame_parts AND FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME flashvm_resource_frame_parts_example COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_parts_example.py $<TARGET_FILE:flashvm_example_frame_parts>
    $<TARGET_FILE:flashvm_resource_frame_oracle>)
  set_tests_properties(flashvm_resource_frame_parts_example PROPERTIES TIMEOUT 30)
endif()

# Root stream/event integration uses the production C89 owner and explicit SDL dummy endpoint.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  foreach(mixed_case IN ITEMS open thread budget stopped_thread event_frame_gate event_finite_worker origin_budget origin_worker)
    add_executable(flashvm_frontend_mixed_${mixed_case} tests/mixed_${mixed_case}.cpp common/audio.c common/audio_trace.c)
    target_link_libraries(flashvm_frontend_mixed_${mixed_case} PRIVATE flashvm SDL2::SDL2)
    set_target_properties(flashvm_frontend_mixed_${mixed_case} PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
    if(MSVC)
      target_compile_options(flashvm_frontend_mixed_${mixed_case} PRIVATE /UNDEBUG)
    else()
      target_compile_options(flashvm_frontend_mixed_${mixed_case} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME flashvm_frontend_mixed_${mixed_case} COMMAND flashvm_frontend_mixed_${mixed_case})
    set_tests_properties(flashvm_frontend_mixed_${mixed_case} PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy" TIMEOUT 15)
  endforeach()
  target_compile_definitions(flashvm_frontend_mixed_budget PRIVATE FVM_DESKTOP_AUDIO_MIX_BYTES=1024UL)
  target_compile_definitions(flashvm_frontend_mixed_origin_budget PRIVATE FVM_DESKTOP_AUDIO_MIX_BYTES=550000UL)
  if(Python3_Interpreter_FOUND)
    add_test(NAME flashvm_player_mixed_pcm COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/mixed_player.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_mixed_pcm PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_player_event_finite COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/event_finite_player.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_event_finite PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_player_mixed_finite COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/mixed_finite_player.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_mixed_finite PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_player_mixed_adpcm_inferred COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/mixed_adpcm_inferred.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_mixed_adpcm_inferred PROPERTIES TIMEOUT 45 SKIP_RETURN_CODE 77)
    add_test(NAME flashvm_player_mixed_gates COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/mixed_gates_player.py $<TARGET_FILE:flashvm_player>)
    set_tests_properties(flashvm_player_mixed_gates PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
  endif()
endif()

# Deterministic FIFO tests compile the actual worker as C89 and use the real SDL mutex SDK.
if(FVM_BUILD_TESTS AND FVM_ENABLE_SDL_AUDIO AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID)
  foreach(mixed_test IN ITEMS mixed_refill mixed_controls mixed_navigation mixed_segments mixed_clipping mixed_authored_stop mixed_gate_controls mixed_headroom mixed_finite)
    add_executable(flashvm_frontend_${mixed_test} tests/${mixed_test}.cpp tests/mixed_worker.c common/audio_trace.c)
    target_link_libraries(flashvm_frontend_${mixed_test} PRIVATE flashvm SDL2::SDL2)
    set_target_properties(flashvm_frontend_${mixed_test} PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF CXX_STANDARD 98 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
    if(MSVC)
      target_compile_options(flashvm_frontend_${mixed_test} PRIVATE /UNDEBUG)
    else()
      target_compile_options(flashvm_frontend_${mixed_test} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME flashvm_frontend_${mixed_test} COMMAND flashvm_frontend_${mixed_test})
  endforeach()
endif()

# Workspace orchestration checks are optional when this component is detached.
if(FVM_BUILD_TESTS AND Python3_Interpreter_FOUND AND NOT CMAKE_CROSSCOMPILING)
  foreach(check frontend_packages sdl_bootstrap)
    set(workspace_check "${PROJECT_SOURCE_DIR}/../tools/test_${check}.py")
    if(EXISTS "${workspace_check}")
      add_test(NAME flashvm_workspace_${check} COMMAND "${Python3_EXECUTABLE}" "${workspace_check}")
      set_tests_properties(flashvm_workspace_${check} PROPERTIES TIMEOUT 60)
    endif()
  endforeach()
endif()

# EN/RU: All desktop example/test targets consume build-local movies.
# Все цели тестов/примеров desktop используют фильмы из каталога сборки.
if(TARGET fvm_player_movies)
    add_dependencies(flashvm_player_host fvm_player_movies)
    foreach(example loading image_loading unload_loading playback_control playback_mailbox frame_capture frame_parts)
        if(TARGET flashvm_example_${example})
            add_dependencies(flashvm_example_${example} fvm_player_movies)
        endif()
    endforeach()
endif()
