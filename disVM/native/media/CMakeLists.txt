# Copyright (c) 2026 bhgv
# EN: Portable PCM drivers and optional hosted StyxRPC publication.
# RU: Переносимые PCM-драйверы и необязательная публикация StyxRPC.
cmake_minimum_required(VERSION 3.10)
project(DisvmMedia LANGUAGES C)
include(CTest)
set(oss_default OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(oss_default ON)
endif()
option(DVM_MEDIA_OSS "Build Linux OSS device" ${oss_default})
option(DVM_MEDIA_EVDEV "Build explicitly selected Linux evdev input provider" ${oss_default})
option(DVM_MEDIA_SDL2 "Build bundled SDL2 PCM and focused input providers" OFF)
option(DVM_MEDIA_HOSTED "Build hosted StyxRPC PCM publication" OFF)
set(camera_default OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND DVM_MEDIA_SDL2)
    set(camera_default ON)
endif()
option(DVM_MEDIA_V4L2 "Build shared Linux V4L2 camera provider (SDL2 conversion)" ${camera_default})
set(DVM_MEDIA_DISVM "" CACHE FILEPATH "Built DisVM executable for mounted PCM tests")
set(DVM_MEDIA_LIMBO "" CACHE FILEPATH "Matching bootstrap Limbo compiler for mounted PCM tests")
add_library(disvm_pcm STATIC pcm_stream.c)
target_include_directories(disvm_pcm PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(disvm_pcm PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
if(DVM_MEDIA_OSS)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "DVM_MEDIA_OSS is the Linux OSS adapter")
    endif()
    include(CheckIncludeFile)
    check_include_file(sys/soundcard.h DVM_MEDIA_HAVE_OSS)
    if(NOT DVM_MEDIA_HAVE_OSS)
        message(FATAL_ERROR "OSS headers are absent; disable DVM_MEDIA_OSS or use the SDL2 adapter")
    endif()
    target_sources(disvm_pcm PRIVATE pcm_oss.c)
    target_compile_definitions(disvm_pcm PUBLIC DVM_MEDIA_HAS_OSS=1)
endif()
if(DVM_MEDIA_SDL2)
    if(NOT TARGET SDL2-static AND NOT TARGET SDL2)
        add_subdirectory(../../../external/sdl2 "${CMAKE_CURRENT_BINARY_DIR}/sdl2" EXCLUDE_FROM_ALL)
    endif()
    if(TARGET SDL2-static)
        target_link_libraries(disvm_pcm PUBLIC SDL2-static)
    else()
        target_link_libraries(disvm_pcm PUBLIC SDL2)
    endif()
    target_sources(disvm_pcm PRIVATE pcm_sdl.c)
    target_compile_definitions(disvm_pcm PUBLIC DVM_MEDIA_HAS_SDL=1)
endif()
if(DVM_MEDIA_HOSTED)
    if(NOT TARGET StyxRpc::serve)
        find_package(StyxRpc CONFIG REQUIRED)
    endif()
    add_library(disvm_input_tree STATIC input_tree.c)
    target_include_directories(disvm_input_tree PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(disvm_input_tree PUBLIC StyxRpc::serve)
    set_target_properties(disvm_input_tree PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    if(DVM_MEDIA_SDL2)
        add_library(disvm_input_sdl STATIC input_sdl.c input_sdl_map.c input_sdl_keys.c)
        target_include_directories(disvm_input_sdl PRIVATE
            "../../../flashVM/frontend/common" "../../../flashVM/include")
        target_link_libraries(disvm_input_sdl PUBLIC disvm_input_tree)
        if(TARGET SDL2-static)
            target_link_libraries(disvm_input_sdl PUBLIC SDL2-static)
        else()
            target_link_libraries(disvm_input_sdl PUBLIC SDL2)
        endif()
        set_target_properties(disvm_input_sdl PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    endif()
    if(DVM_MEDIA_EVDEV)
        if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
            message(FATAL_ERROR "DVM_MEDIA_EVDEV requires Linux")
        endif()
        include(CheckIncludeFile)
        check_include_file(linux/input.h DVM_MEDIA_HAVE_EVDEV)
        if(NOT DVM_MEDIA_HAVE_EVDEV)
            message(FATAL_ERROR "Linux evdev headers absent; disable DVM_MEDIA_EVDEV")
        endif()
        add_library(disvm_input_evdev STATIC input_evdev.c input_evdev_map.c input_evdev_keys.c)
        target_link_libraries(disvm_input_evdev PUBLIC disvm_input_tree)
        set_target_properties(disvm_input_evdev PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
        add_executable(disvm-input-device input_device.c)
        target_link_libraries(disvm-input-device PRIVATE disvm_input_evdev StyxRpc::launch)
        set_target_properties(disvm-input-device PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    endif()
    add_library(disvm_camera_tree STATIC camera_tree.c)
    target_include_directories(disvm_camera_tree PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(disvm_camera_tree PUBLIC StyxRpc::serve)
    set_target_properties(disvm_camera_tree PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    if(DVM_MEDIA_V4L2)
        if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT DVM_MEDIA_SDL2)
            message(FATAL_ERROR "DVM_MEDIA_V4L2 requires Linux and DVM_MEDIA_SDL2")
        endif()
        set(camera_frontend "${CMAKE_CURRENT_SOURCE_DIR}/../../../flashVM/frontend/linux")
        add_library(disvm_camera_v4l2 STATIC camera_v4l2.c "${camera_frontend}/camera_device.c")
        target_include_directories(disvm_camera_v4l2 PUBLIC "${camera_frontend}"
            "../../../flashVM/include")
        target_link_libraries(disvm_camera_v4l2 PUBLIC disvm_camera_tree)
        if(TARGET SDL2-static)
            target_link_libraries(disvm_camera_v4l2 PUBLIC SDL2-static)
        else()
            target_link_libraries(disvm_camera_v4l2 PUBLIC SDL2)
        endif()
        set_target_properties(disvm_camera_v4l2 PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_executable(disvm-camera-device camera_device.c)
        target_link_libraries(disvm-camera-device PRIVATE disvm_camera_v4l2 StyxRpc::launch)
        set_target_properties(disvm-camera-device PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    endif()
    add_library(disvm_pcm_tree STATIC pcm_tree.c pcm_queue_fid.c)
    target_link_libraries(disvm_pcm_tree PUBLIC disvm_pcm StyxRpc::serve)
    set_target_properties(disvm_pcm_tree PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    if(UNIX AND NOT ANDROID)
        add_executable(disvm-pcm-device device.c)
        target_link_libraries(disvm-pcm-device PRIVATE disvm_pcm_tree)
        set_target_properties(disvm-pcm-device PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    endif()
endif()
if(BUILD_TESTING)
    add_executable(disvm-pcm-stream-test tests/stream.c tests/fake.c)
    target_link_libraries(disvm-pcm-stream-test PRIVATE disvm_pcm)
    set_target_properties(disvm-pcm-stream-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
    add_test(NAME disvm-pcm-stream COMMAND disvm-pcm-stream-test)
    if(DVM_MEDIA_SDL2 AND NOT ANDROID)
        add_executable(disvm-pcm-sdl-test tests/sdl.c)
        target_link_libraries(disvm-pcm-sdl-test PRIVATE disvm_pcm)
        set_target_properties(disvm-pcm-sdl-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-sdl-dummy COMMAND disvm-pcm-sdl-test)
        set_tests_properties(disvm-pcm-sdl-dummy PROPERTIES TIMEOUT 10)
    endif()
    if(DVM_MEDIA_HOSTED AND UNIX AND NOT ANDROID)
        if(APPLE)
            set(pcm_test_port mac)
        else()
            set(pcm_test_port linux)
        endif()
        add_executable(disvm-input-wire-test tests/input_wire.c tests/input_fixture.c)
        target_link_libraries(disvm-input-wire-test PRIVATE disvm_input_tree StyxRpc::launch)
        set_target_properties(disvm-input-wire-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-input-wire COMMAND disvm-input-wire-test)
        set_tests_properties(disvm-input-wire PROPERTIES TIMEOUT 20)
        if(DVM_MEDIA_SDL2)
            add_executable(disvm-input-sdl-test tests/input_sdl.c tests/input_sdl_fixture.c)
            target_link_libraries(disvm-input-sdl-test PRIVATE disvm_input_sdl StyxRpc::launch)
            set_target_properties(disvm-input-sdl-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
            add_test(NAME disvm-input-sdl COMMAND disvm-input-sdl-test)
            set_tests_properties(disvm-input-sdl PROPERTIES TIMEOUT 25)
        endif()
        if(DVM_MEDIA_EVDEV)
            add_executable(disvm-input-evdev-test tests/input_evdev.c tests/input_evdev_fixture.c)
            target_link_libraries(disvm-input-evdev-test PRIVATE disvm_input_evdev StyxRpc::launch)
            set_target_properties(disvm-input-evdev-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
            add_test(NAME disvm-input-evdev COMMAND disvm-input-evdev-test)
            set_tests_properties(disvm-input-evdev PROPERTIES TIMEOUT 20)
        endif()
        add_executable(disvm-camera-wire-test tests/camera_wire.c tests/camera_fixture.c)
        target_link_libraries(disvm-camera-wire-test PRIVATE disvm_camera_tree StyxRpc::launch)
        set_target_properties(disvm-camera-wire-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-camera-wire COMMAND disvm-camera-wire-test)
        set_tests_properties(disvm-camera-wire PROPERTIES TIMEOUT 15)
        add_executable(disvm-pcm-queue-test tests/queue.c tests/queue_worker.c tests/fake.c
            ../../../flashVM/src/styxrpc/pcm_queue.c ../../../flashVM/src/styxrpc/pcm_queue_worker.c
            ../../../flashVM/ports/${pcm_test_port}/thread.c
            ../../../flashVM/ports/${pcm_test_port}/channel_sync.c)
        target_include_directories(disvm-pcm-queue-test PRIVATE ../../../flashVM/include)
        target_link_libraries(disvm-pcm-queue-test PRIVATE disvm_pcm_tree StyxRpc::launch)
        set_target_properties(disvm-pcm-queue-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-queue COMMAND disvm-pcm-queue-test)
        add_test(NAME disvm-pcm-queue-legacy COMMAND disvm-pcm-queue-test legacy)
        add_test(NAME disvm-pcm-queue-worker COMMAND disvm-pcm-queue-test worker)
        add_test(NAME disvm-pcm-queue-worker-failure COMMAND disvm-pcm-queue-test worker-fail)
        add_test(NAME disvm-pcm-queue-worker-disconnect COMMAND disvm-pcm-queue-test worker-disconnect)
        set_tests_properties(disvm-pcm-queue disvm-pcm-queue-legacy disvm-pcm-queue-worker
            disvm-pcm-queue-worker-failure disvm-pcm-queue-worker-disconnect PROPERTIES TIMEOUT 15)
        add_executable(disvm-pcm-wire-test tests/wire.c tests/fake.c
            ../../../flashVM/src/styxrpc/pcm.c)
        target_include_directories(disvm-pcm-wire-test PRIVATE ../../../flashVM/include)
        target_link_libraries(disvm-pcm-wire-test PRIVATE disvm_pcm_tree StyxRpc::launch)
        set_target_properties(disvm-pcm-wire-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-wire COMMAND disvm-pcm-wire-test)
        set_tests_properties(disvm-pcm-wire PROPERTIES TIMEOUT 15)
        add_test(NAME disvm-pcm-flashvm-adapter COMMAND disvm-pcm-wire-test adapter)
        set_tests_properties(disvm-pcm-flashvm-adapter PROPERTIES TIMEOUT 15)
        add_executable(disvm-pcm-capture-test tests/capture.c
            ../../../flashVM/src/styxrpc/pcm.c
            ../../../flashVM/src/styxrpc/player_pcm_capture.c
            ../../../flashVM/src/styxrpc/player_pcm_resample.c)
        target_include_directories(disvm-pcm-capture-test PRIVATE
            ../../../flashVM/include ../../../flashVM/src/styxrpc)
        target_link_libraries(disvm-pcm-capture-test PRIVATE disvm_pcm_tree StyxRpc::launch)
        set_target_properties(disvm-pcm-capture-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-paired-capture COMMAND disvm-pcm-capture-test)
        add_test(NAME disvm-pcm-paired-overrun COMMAND disvm-pcm-capture-test overrun)
        add_test(NAME disvm-pcm-paired-retire-timeout COMMAND disvm-pcm-capture-test timeout)
        set_tests_properties(disvm-pcm-paired-capture disvm-pcm-paired-overrun
            disvm-pcm-paired-retire-timeout PROPERTIES TIMEOUT 15)
        add_executable(disvm-pcm-owner-test tests/capture_owner.c
            ../../../flashVM/src/styxrpc/player_microphone.c)
        target_include_directories(disvm-pcm-owner-test PRIVATE
            ../../../flashVM/include ../../../flashVM/src/styxrpc)
        target_link_libraries(disvm-pcm-owner-test PRIVATE StyxRpc::launch)
        set_target_properties(disvm-pcm-owner-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-paired-owner COMMAND disvm-pcm-owner-test)
        set_tests_properties(disvm-pcm-paired-owner PROPERTIES TIMEOUT 5)
        add_executable(disvm-pcm-async-output-test tests/playback_async.c
            ../../../flashVM/src/styxrpc/pcm.c ../../../flashVM/src/styxrpc/pcm_async.c
            ../../../flashVM/ports/${pcm_test_port}/thread.c
            ../../../flashVM/ports/${pcm_test_port}/channel_sync.c)
        target_include_directories(disvm-pcm-async-output-test PRIVATE ../../../flashVM/include)
        target_link_libraries(disvm-pcm-async-output-test PRIVATE disvm_pcm_tree StyxRpc::launch)
        set_target_properties(disvm-pcm-async-output-test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
        add_test(NAME disvm-pcm-async-output COMMAND disvm-pcm-async-output-test)
        add_test(NAME disvm-pcm-async-output-failure COMMAND disvm-pcm-async-output-test fail)
        add_test(NAME disvm-pcm-async-output-disconnect COMMAND disvm-pcm-async-output-test disconnect)
        set_tests_properties(disvm-pcm-async-output disvm-pcm-async-output-failure
            disvm-pcm-async-output-disconnect PROPERTIES TIMEOUT 15)
        if(DVM_MEDIA_DISVM OR DVM_MEDIA_LIMBO)
            if(NOT EXISTS "${DVM_MEDIA_DISVM}" OR NOT EXISTS "${DVM_MEDIA_LIMBO}")
                message(FATAL_ERROR "Mounted tests require both DisVM runtime and Limbo compiler")
            endif()
            find_package(PythonInterp 3 REQUIRED)
            foreach(mode interpreter jit)
                set(mode_args)
                if(mode STREQUAL "jit")
                    set(mode_args --jit)
                endif()
                add_test(NAME "disvm-input-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                    --provider "$<TARGET_FILE:disvm-input-wire-test>" --runtime "${DVM_MEDIA_DISVM}"
                    --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                    --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_input.b"
                    --marker "PASS mounted DVI1 input" ${mode_args})
                set_tests_properties("disvm-input-mounted-${mode}" PROPERTIES TIMEOUT 35)
                if(DVM_MEDIA_SDL2)
                    add_test(NAME "disvm-input-sdl-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                        --provider "$<TARGET_FILE:disvm-input-sdl-test>" --runtime "${DVM_MEDIA_DISVM}"
                        --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_sdl_input.b"
                        --marker "PASS mounted SDL DVI1" ${mode_args})
                    set_tests_properties("disvm-input-sdl-mounted-${mode}" PROPERTIES TIMEOUT 35)
                endif()
                if(DVM_MEDIA_EVDEV)
                    add_test(NAME "disvm-input-evdev-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                        --provider "$<TARGET_FILE:disvm-input-evdev-test>" --runtime "${DVM_MEDIA_DISVM}"
                        --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_evdev.b"
                        --marker "PASS mounted evdev DVI1" ${mode_args})
                    add_test(NAME "disvm-input-evdev-refusal-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                        --provider "$<TARGET_FILE:disvm-input-device>" --runtime "${DVM_MEDIA_DISVM}"
                        --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_evdev_refusal.b"
                        --marker "PASS absent native evdev refusal"
                        --provider-arg=101 --provider-arg=81 --provider-arg=/dev/input/event4294967295 ${mode_args})
                    set_tests_properties("disvm-input-evdev-mounted-${mode}" "disvm-input-evdev-refusal-${mode}"
                        PROPERTIES TIMEOUT 35)
                endif()
                add_test(NAME "disvm-camera-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                    --provider "$<TARGET_FILE:disvm-camera-wire-test>" --runtime "${DVM_MEDIA_DISVM}"
                    --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                    --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_camera.b"
                    --marker "PASS mounted camera RGBA" ${mode_args})
                set_tests_properties("disvm-camera-mounted-${mode}" PROPERTIES TIMEOUT 35)
                if(DVM_MEDIA_V4L2)
                    add_test(NAME "disvm-camera-v4l2-refusal-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                        --provider "$<TARGET_FILE:disvm-camera-device>" --runtime "${DVM_MEDIA_DISVM}"
                        --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_camera_refusal.b"
                        --marker "PASS absent native camera refusal"
                        --provider-arg=/dev/video4294967295 --provider-arg=17 --provider-arg=19 ${mode_args})
                    set_tests_properties("disvm-camera-v4l2-refusal-${mode}" PROPERTIES TIMEOUT 35)
                endif()
                add_test(NAME "disvm-pcm-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                    --provider "$<TARGET_FILE:disvm-pcm-wire-test>" --runtime "${DVM_MEDIA_DISVM}"
                    --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                    ${mode_args})
                set_tests_properties("disvm-pcm-mounted-${mode}" PROPERTIES TIMEOUT 35)
                add_test(NAME "disvm-pcm-queue-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                    --provider "$<TARGET_FILE:disvm-pcm-queue-test>" --runtime "${DVM_MEDIA_DISVM}"
                    --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                    --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_queue.b"
                    --marker "PASS mounted DQP1" ${mode_args})
                set_tests_properties("disvm-pcm-queue-mounted-${mode}" PROPERTIES TIMEOUT 35)
                if(DVM_MEDIA_SDL2)
                    add_test(NAME "disvm-pcm-queue-sdl-mounted-${mode}" COMMAND "${PYTHON_EXECUTABLE}"
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted.py"
                        --provider "$<TARGET_FILE:disvm-pcm-device>" --runtime "${DVM_MEDIA_DISVM}"
                        --limbo "${DVM_MEDIA_LIMBO}" --module "${CMAKE_CURRENT_SOURCE_DIR}/../../upstream/module"
                        --source "${CMAKE_CURRENT_SOURCE_DIR}/tests/mounted_queue.b"
                        --marker "PASS mounted DQP1" --provider-arg=sdl --provider-arg=-
                        --provider-arg=48000 --provider-arg=2 --provider-arg=playback ${mode_args})
                    set_tests_properties("disvm-pcm-queue-sdl-mounted-${mode}" PROPERTIES
                        TIMEOUT 35 ENVIRONMENT "SDL_AUDIODRIVER=dummy")
                endif()
            endforeach()
        endif()
    endif()
endif()
