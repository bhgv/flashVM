# Copyright (c) 2026 bhgv
# EN: Configure, build, test and install the workspace projects selected by the caller.
# RU: Настраивать, собирать, проверять и устанавливать выбранные проекты рабочего пространства.


# EN: Run CTest in directory with optional test arguments. Return the CTest status.
# An empty selection fails.
# RU: Запустить CTest в directory с дополнительными аргументами и вернуть статус.
# Пустой набор проверок считается ошибкой.
run_tests() {
    local directory=$1 listing
    shift
    listing=$(cd "$directory" && "$ctest" -N -C "$config" "$@")
    if [[ ! "$listing" =~ Total[[:space:]]Tests:[[:space:]]([0-9]+) ]] || [[ "${BASH_REMATCH[1]}" == 0 ]]; then
        fail "No tests found in $directory"
    fi
    (cd "$directory" && "$ctest" -C "$config" --output-on-failure "$@")
}


# EN: Build bundled SDL2 in directory. If its generated Wayland sources fail
# on marshal flags, reconfigure using source and retry once with Wayland off.
# Preserve the build output and propagate failure on either unrelated errors or a failed retry.
# RU: Собрать встроенную SDL2 в directory. Если сгенерированный код Wayland
# не собирается из-за marshal flags, повторить конфигурацию source и сборку без Wayland.
# Вывести журнал сборки и передать статус посторонней ошибки или неудачной повторной сборки.
build_bundled_sdl() {
    local directory=$1 source=$2 log status
    log=$(mktemp "$TMPDIR/sdl2-build.XXXXXXXX")
    if "$cmake" --build "$directory" --config "$config" -- "-j$jobs" 2>&1 | tee "$log"; then
        rm -f -- "$log"
        return 0
    else
        status=$?
    fi

    if ! grep -Fq 'wayland-generated-protocols/' "$log" ||
        ! grep -Fq 'WAYLAND_wl_proxy_marshal_flags' "$log"; then
        rm -f -- "$log"
        return "$status"
    fi
    rm -f -- "$log"
    printf '%s\n' 'Bundled SDL2 Wayland protocol does not compile. Retrying with the other detected drivers.' >&2
    (cd "$directory" && "$cmake" "$source" -DSDL_WAYLAND=OFF)
    "$cmake" --build "$directory" --config "$config" -- "-j$jobs"
}


# EN: Configure and build project from a repository-relative source and the
# remaining CMake options. Install and test when selected. Build failures propagate.
# RU: Настроить и собрать project из source относительно корня и остальных
# параметров CMake. По запросу установить и проверить. Ошибки сборки передаются вызывающему.
build_project() {
    local project=$1 source=$2
    shift 2
    local bundled_sdl=0 argument
    if [[ "$source" == flashVM && -z "$SDL2_SDK_DIR" ]]; then
        for argument in "$@"; do
            if [[ "$argument" == -DFVM_BUILD_DESKTOP_FRONTEND=ON ]]; then
                bundled_sdl=1
                break
            fi
        done
    fi
    mkdir -p "$build_root/$project"
    # CMake 3.10 uses a positional source path from the build directory.
    (cd "$build_root/$project" && "$cmake" "$ROOT/$source" \
        "-DCMAKE_BUILD_TYPE=$config" "-DBUILD_TESTING=$tests" "$@")
    if [[ "$bundled_sdl" == 1 ]]; then
        build_bundled_sdl "$build_root/$project" "$ROOT/$source"
    else
        "$cmake" --build "$build_root/$project" --config "$config" -- "-j$jobs"
    fi
    if [[ "$install_outputs" == 1 ]]; then
        if [[ "$project" == vm-* ]]; then
            bash "$ROOT/tools/install-workspace.sh" --projects vm --build-root "$build_root" --out "$out_root" --config "$config" --vm-build "$build_root/$project"
        else
            bash "$ROOT/tools/install-workspace.sh" --projects "$project" --build-root "$build_root" --out "$out_root" --config "$config"
        fi
    fi
    if [[ "$tests" == ON ]]; then
        run_tests "$build_root/$project"
    fi
}


# EN: Configure one VM profile and keep build products per presentation host.
# RU: Настроить один профиль VM и хранить результаты отдельно для каждого хоста.
# Parameters: output name, absolute DEFS path and frontend. Build errors propagate.
# Параметры: имя каталога сборки, абсолютный путь к DEFS и фронтенд. Ошибки передаются вызывающему.
build_vm_profile() {
    local output=$1 definitions=$2 frontend=$3
    local sdl=OFF sdl3_gpu=OFF clutter=OFF framebuffer=OFF
    local media_options=()
    # EN: Initialize only the required pinned checkout, never a system SDK.
    # RU: Инициализировать только нужные закреплённые исходники, не системный SDK.
    if grep -Eq '^[[:space:]]*MEDIA[[:space:]]*(#.*)?$' "$definitions"; then
        media_options=("-DFVM_FFMPEG_JOBS=$jobs")
        if [[ ! -f "$ROOT/external/ffmpeg/upstream/configure" ]]; then
            git -C "$ROOT" submodule update --init external/ffmpeg/upstream
        fi
    fi
    local styx_options=(-UFVM_ENABLE_STYXRPC)
    if [[ "$output" == vm && -n "$styx_sdk" ]]; then
        styx_options=(-DFVM_ENABLE_STYXRPC=ON "-DCMAKE_PREFIX_PATH=$styx_sdk")
    fi
    if [[ "$player" != ON ]] || grep -q '^NO_GRAPHICS[[:space:]]*$' "$definitions"; then
        frontend=none
    fi
    case "$frontend" in
        sdl) sdl=ON ;;
        sdl3-gpu) sdl3_gpu=ON ;;
        clutter3d) clutter=ON ;;
        fb) framebuffer=ON ;;
    esac
    case "$frontend" in
        sdl3-gpu | clutter3d | fb) output="$output-$frontend" ;;
    esac
    if [[ "$frontend" == clutter3d && "$clutter_managed" == 1 ]]; then
        output="$output-$clutter_renderer"
    fi
    build_project "$output" flashVM "-DFVM_DEFS_FILE=$definitions" "-DFVM_BUILD_TESTS=$tests" \
        -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_REFERENCE_RUNNER=ON \
        "-DFVM_BUILD_DESKTOP_FRONTEND=$sdl" "-DFVM_ENABLE_SDL_AUDIO=$sdl" "-DSDL2_DIR=$SDL2_SDK_DIR" \
        "-DFVM_EXAMPLE_SDL3_GPU=$sdl3_gpu" "-DSDL3_DIR=${SDL3_DIR:-}" \
        "-DFVM_EXAMPLE_CLUTTER3D=$clutter" "-DFVM_CLUTTER3D_SDK=$clutter_sdk" \
        "-DFVM_EXAMPLE_LINUX_FB=$framebuffer" "${styx_options[@]}" "${media_options[@]}"
}

# Native host tools bootstrap without requiring CMake, Make or an installed mk.
if has iyacc || has limbo-bootstrap || [[ "$need_limbo" == 1 ]]; then
    BUILD_ROOT="$build_root" "$ROOT/tools/build-native.sh" iyacc
    IYACC_EXECUTABLE="$build_root/iyacc/iyacc"
    IYACC_ROOT="$build_root/iyacc"
elif has mk; then
    BUILD_ROOT="$build_root" "$ROOT/tools/build-native.sh" mk
fi
if [[ "$tests" == ON ]]; then
    if has mk || has iyacc || [[ "$need_limbo" == 1 ]]; then
        "${PYTHON:-python3}" "$ROOT/tools/mk/tests/smoke.py" "$build_root/mk/mk"
    fi
    if has iyacc || [[ "$need_limbo" == 1 ]]; then
        "${PYTHON:-python3}" "$ROOT/tools/iyacc/tests/smoke.py" "$build_root/iyacc/iyacc" \
            "$build_root/iyacc" "$ROOT/tools/limbo-bootstrap/upstream/limbo/limbo.y" \
            "$ROOT/tools/limbo-bootstrap/upstream/limbo/y.tab.h"
    fi
fi
if [[ "$need_cocor" == 1 ]] || has cocor; then
    build_project cocor tools/coco-r-C
fi
if [[ "$need_limbo" == 1 ]] || has limbo-bootstrap; then
    build_project limbo-bootstrap tools/limbo-bootstrap "-DIYACC_EXECUTABLE=${IYACC_EXECUTABLE:-}" "-DIYACC_ROOT=${IYACC_ROOT:-}"
fi
if has cocor-limbo; then
    build_project cocor-limbo tools/coco-r-limbo \
        "-DLIMBO_EXECUTABLE=$LIMBO_EXECUTABLE" "-DLIMBO_MODULE_DIR=$LIMBO_MODULE_DIR"
fi
if has cocor-as; then
    build_project cocor-as tools/coco-r-as
fi
styx_sdk=
terminal_sdk=
if [[ $(uname -s) == Linux && $(getconf LONG_BIT) == 64 ]] && { has vm || has disvm-runtime; }; then
    source "$ROOT/tools/build-paired-sdk.sh"
    if has vm; then
        styx_sdk="$build_root/paired-sdk"
        build_flashvm_styx_sdk
    fi
    if has disvm-runtime; then
        build_disvm_styx_sdk
        terminal_sdk="$build_root/paired-native"
    fi
fi
for project in vm compilers as1 as2 as3 limbo fir linker symbols disvm disvm-host disvm-runtime ide; do
    has "$project" || continue
    args=()
    case "$project" in
        vm)
            if [[ -z "$vm_profiles" ]]; then
                build_vm_profile vm "$ROOT/flashVM/DEFS.txt" "$vm_frontend"
            else
                for profile in "${requested_profiles[@]}"; do
                    case "$profile" in
                        default) definitions="$ROOT/flashVM/DEFS.txt" ;;
                        player) definitions="$ROOT/flashVM/cmake/profiles/player-jit.defs" ;;
                        *) definitions="$ROOT/flashVM/cmake/profiles/$profile.defs" ;;
                    esac
                    build_vm_profile "vm-$profile" "$definitions" "$vm_frontend"
                done
            fi
            if has desktop-ide; then
                # EN: The windowed IDE uses the ordinary SDL2 player alongside selected demos.
                # RU: Для оконной IDE нужен штатный плеер SDL2 вместе с выбранными демо.
                ide_frontend=$vm_frontend
                if [[ "$player" == ON && "$vm_frontend" != none ]]; then
                    ide_frontend=sdl
                fi
                if [[ -n "$vm_profiles" || "$ide_frontend" != "$vm_frontend" ]]; then
                    build_vm_profile vm "$ROOT/flashVM/DEFS.txt" "$ide_frontend"
                fi
            fi
            continue
            ;;
        compilers | fir | symbols | as1 | as2 | as3 | limbo)
            source=compiler
            case "$project" in as1 | as2 | as3 | limbo) source="compiler/$project" ;; esac
            [[ "$project" != fir ]] || source=fir/v1
            [[ "$project" != fir ]] || args+=("-DFIR_TABLE_CORE_ROOT=$ROOT/common/table")
            [[ "$project" != symbols ]] || source=compiler/limbo/symbols
            args+=("-DCOCOR_ROOT=$COCOR_ROOT" "-DCOCOR_EXECUTABLE=$COCOR_EXECUTABLE")
            ;;
        linker)
            source=linker
            args+=("-DSWL_ZLIB_ROOT=$ROOT/flashVM/external/zlib")
            ;;
        disvm)
            source=disVM
            args+=("-DDVM_NATIVE_REGISTERS=${DVM_NATIVE_REGISTERS:-OFF}")
            args+=("-DDVM_LIMBO_EXECUTABLE=$LIMBO_EXECUTABLE")
            args+=("-DDVM_FLASHVM_SOURCE_ROOT=$ROOT/flashVM")
            ;;
        disvm-runtime)
            source=disVM/runtime
            args+=("-DDVM_RUNTIME_TESTS=$tests" "-DDVM_LEGACY_IMAGE=" "-DDVM_TERMINAL_LAUNCH_SDK=$terminal_sdk")
            args+=("-DDVM_FLASHVM_SOURCE_ROOT=$ROOT/flashVM")
            desktop_bytecode=OFF
            if has desktop-ide; then
                desktop_bytecode=ON
            fi
            as_view_build="$build_root/as2"
            if has compilers; then
                as_view_build="$build_root/compilers/as2"
            fi
            args+=("-DDVM_DESKTOP_BYTECODE=$desktop_bytecode" -DDVM_RUNTIME_COMPILER=ON
                "-DDVM_COMPILER_FIR_INCLUDE=$ROOT/fir/v1/include"
                "-DDVM_COMPILER_FIR_LIB=$build_root/fir"
                "-DDVM_COMPILER_SWL_INCLUDE=$ROOT/linker/include"
                "-DDVM_COMPILER_SWL_LIB=$build_root/linker"
                "-DDVM_FIR_SOURCE_COMPILER=$build_root/fir/fir1_source"
                "-DDVM_FIR_COMPILER=$build_root/fir/fir1"
                "-DDVM_FIR_OPTIMIZER=$build_root/fir/fir1_opt"
                "-DDVM_SWF_LINKER=$build_root/linker/swl"
                "-DDVM_AS_VIEW_COMPILER=$as_view_build/view/as2_viewc"
                "-DDVM_COMPILER_AS2_VIEW_INCLUDE=$ROOT/compiler/as2/view"
                "-DDVM_COMPILER_AS2_VIEW_LIBRARY=$as_view_build/view/libas2_view.a"
                "-DDVM_COMPILER_AS2_FRONTEND_LIBRARY=$as_view_build/frontend/libas2_frontend.a")
            if [[ -f "$build_root/disvm/console-check.dis" ]]; then
                args+=("-DDVM_LEGACY_IMAGE=$build_root/disvm/console-check.dis")
            fi
            ;;
        disvm-host)
            source=disVM/host
            args+=("-DDVM_FLASHVM_SOURCE_ROOT=$ROOT/flashVM")
            args+=("-DDVM_FLASHVM_LIBRARIES=${DVM_FLASHVM_LIBRARIES:-}")
            ;;
        ide)
            source=ide/dis
            args+=("-DUIBRIDGE_SOURCE_ROOT=$ROOT/disVM" "-DIDE_AS_SOURCE_ROOT=$ROOT/ide/as2")
            args+=("-DAS2_PARSE_EXECUTABLE=${AS2_PARSE_EXECUTABLE:-}" "-DNODE_EXECUTABLE=${NODE_EXECUTABLE:-}")
            args+=("-DLIMBO_EXECUTABLE=$LIMBO_EXECUTABLE")
            args+=("-DFIR_SOURCE_EXECUTABLE=")
            if has fir && [[ "$tests" == ON ]]; then
                args+=("-DFIR_SOURCE_EXECUTABLE=$build_root/fir/fir1_source")
            fi
            if has symbols && [[ "$tests" == ON ]]; then
                args+=("-DSBLMAP_EXECUTABLE=$build_root/symbols/sblmap")
            fi
            # Always reset the cached reference runner; a previous build must not
            # silently enable runtime execution after the override is removed.
            args+=("-DEMU_EXECUTABLE=" "-DLIMBO_MODULE_DIR=$LIMBO_MODULE_DIR")
            if [[ "$ide_runtime" == 1 ]]; then
                args+=(-DBUILD_TESTING=ON "-DEMU_EXECUTABLE=$EMU_EXECUTABLE")
            fi
            ;;
    esac
    build_project "$project" "$source" "${args[@]}"
done
if [[ "$install_outputs" == 1 ]]; then
    if has desktop-ide; then
        bash "$ROOT/tools/install-workspace.sh" --projects desktop-ide --build-root "$build_root" --out "$out_root" --config "$config"
    fi
    for project in mk iyacc; do
        if [[ -f "$build_root/$project/$project" || -f "$build_root/$project/$project.exe" ]]; then
            bash "$ROOT/tools/install-workspace.sh" --projects "$project" --build-root "$build_root" --out "$out_root" --config "$config"
        fi
    done
fi
if has ide && [[ "$tests" == ON ]]; then
    "${PYTHON:-python3}" -m unittest discover -s "$ROOT/ide/tests"
fi
if [[ "$demo" == 1 && "$ide_runtime" == 0 ]]; then
    printf 'Build complete: %s\n' "$build_root"
    printf '%s\n' 'NOT RUN: --demo for the module-only ide target needs its reference emu. Compilation succeeded; select disvm-runtime or desktop-ide for applications on DisVM.' >&2
    exit 3
fi
if [[ "$demo" == 1 ]]; then
    demo_test=ide_dis_navigation_mode_
    [[ "$demo_example" != history ]] || demo_test=ide_dis_history_example_mode_
    [[ "$demo_example" != replaceall ]] || demo_test=ide_dis_replaceall_example_mode_
    run_tests "$build_root/ide" -R "^${demo_test}[01]$" -V
fi
printf 'Build complete: %s\n' "$build_root"
