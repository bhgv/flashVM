# Copyright (c) 2026 bhgv
# EN: Match the host Wayland scanner to the target SDL2 headers and refresh generated sources.
# RU: Подбирать сканер Wayland для целевых заголовков SDL2 и обновлять сгенерированные исходники.


# EN: Select WAYLAND_SCANNER for the bundled SDL2 subdirectory. With no compatible
# scanner, disable SDL_WAYLAND in the caller's scope and retry on the next configure.
# RU: Выбрать WAYLAND_SCANNER для встроенной SDL2. Если совместимого сканера нет,
# отключить SDL_WAYLAND в области вызова и повторить проверку при новой конфигурации.
function(fvm_select_sdl2_wayland)
    find_package(PkgConfig QUIET)
    if(NOT PKG_CONFIG_FOUND)
        return()
    endif()
    # EN: Share the SDK lookup with CheckWayland in upstream SDL2.
    # RU: Использовать тот же результат поиска SDK, что и CheckWayland в SDL2.
    pkg_check_modules(PKG_WAYLAND QUIET
        "wayland-client>=1.18" wayland-egl wayland-cursor egl "xkbcommon>=0.5.0")
    if(NOT PKG_WAYLAND_FOUND)
        return()
    endif()

    # EN: Use SDL2's system include precedence. A regular toolchain -I must
    # take priority over the pkg-config SDK here as it does when compiling SDL2.
    # RU: Сохранить приоритет путей SDL2. Обычный -I из инструментов сборки
    # должен опережать системные заголовки SDK из pkg-config и при проверке.
    include(CheckCSourceCompiles)
    set(CMAKE_REQUIRED_INCLUDES "")
    set(CMAKE_REQUIRED_FLAGS "")
    if(CMAKE_INCLUDE_SYSTEM_FLAG_C)
        foreach(directory IN LISTS PKG_WAYLAND_INCLUDE_DIRS)
            string(APPEND CMAKE_REQUIRED_FLAGS " ${CMAKE_INCLUDE_SYSTEM_FLAG_C}\"${directory}\"")
        endforeach()
    else()
        set(CMAKE_REQUIRED_INCLUDES "${PKG_WAYLAND_INCLUDE_DIRS}")
    endif()
    set(CMAKE_REQUIRED_QUIET TRUE)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    unset(FVM_SDL2_WAYLAND_MARSHAL_FLAGS CACHE)
    check_c_source_compiles([=[
        #include <wayland-client-core.h>
        #if WAYLAND_VERSION_MAJOR < 1 || (WAYLAND_VERSION_MAJOR == 1 && WAYLAND_VERSION_MINOR < 20)
        #error Wayland headers predate the marshal flags API
        #endif
        int main(void) {
            (void)&wl_proxy_marshal_flags;
            (void)&wl_proxy_marshal_array_flags;
            return 0;
        }
    ]=] FVM_SDL2_WAYLAND_MARSHAL_FLAGS)

    pkg_get_variable(sdk_scanner wayland-scanner wayland_scanner)
    unset(fvm_host_wayland_scanner CACHE)
    find_program(fvm_host_wayland_scanner NAMES wayland-scanner NO_CMAKE_FIND_ROOT_PATH)
    set(scanners "${WAYLAND_SCANNER}" "${sdk_scanner}" "${fvm_host_wayland_scanner}")
    list(REMOVE_DUPLICATES scanners)
    foreach(scanner IN LISTS scanners)
        if(NOT scanner)
            continue()
        endif()
        execute_process(COMMAND "${scanner}" --version RESULT_VARIABLE scanner_status
            OUTPUT_VARIABLE scanner_output ERROR_VARIABLE scanner_error)
        string(REGEX MATCH "wayland-scanner ([0-9]+\\.[0-9]+\\.[0-9]+)" scanner_version_line
            "${scanner_output}${scanner_error}")
        if(NOT scanner_status STREQUAL "0" OR NOT scanner_version_line)
            continue()
        endif()
        set(scanner_version "${CMAKE_MATCH_1}")
        if(scanner_version VERSION_GREATER_EQUAL "1.20" AND NOT FVM_SDL2_WAYLAND_MARSHAL_FLAGS)
            continue()
        endif()

        # EN: Upstream regeneration depends on XML inputs, so discard protocol output from the previous scanner.
        # RU: SDL2 отслеживает изменения XML, поэтому при смене сканера удаляем его прежний вывод.
        set(scanner_stamp "${CMAKE_CURRENT_BINARY_DIR}/wayland-scanner.txt")
        set(scanner_id "${scanner}\n${scanner_version}\n")
        set(protocol_dir "${CMAKE_CURRENT_BINARY_DIR}/upstream/wayland-generated-protocols")
        set(client_protocol "${protocol_dir}/wayland-client-protocol.h")
        set(stale_marshal_calls "")
        if(scanner_version VERSION_LESS "1.20" AND EXISTS "${client_protocol}")
            file(STRINGS "${client_protocol}" stale_marshal_calls REGEX "wl_proxy_marshal_flags" LIMIT_COUNT 1)
        endif()
        set(previous_scanner "")
        if(EXISTS "${scanner_stamp}")
            file(READ "${scanner_stamp}" previous_scanner)
        endif()
        if(NOT previous_scanner STREQUAL scanner_id OR stale_marshal_calls)
            file(GLOB protocol_outputs "${protocol_dir}/*-client-protocol.h" "${protocol_dir}/*-protocol.c")
            if(protocol_outputs)
                file(REMOVE ${protocol_outputs})
            endif()
            file(WRITE "${scanner_stamp}" "${scanner_id}")
        endif()

        set(WAYLAND_SCANNER "${scanner}" PARENT_SCOPE)
        message(STATUS "Bundled SDL2 Wayland uses wayland-scanner ${scanner_version} (${scanner})")
        return()
    endforeach()

    set(SDL_WAYLAND OFF PARENT_SCOPE)
    message(STATUS "Bundled SDL2 Wayland disabled (no host wayland-scanner compatible with the target headers)")
endfunction()
