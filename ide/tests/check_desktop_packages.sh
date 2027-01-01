#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Build and verify both installed desktop views on the selected Linux64 userspace.
# RU: Собрать и проверить оба установленных рабочих стола в заданной среде Linux64.
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/../.." && pwd) # EN/RU: Workspace sources / исходники проекта.
cd "$root"
arch=${1:?expected x86_64, aarch64 or riscv64} # EN/RU: Required target ABI / целевой ABI.
build=${2:-"$root/build/desktop-matrix"}       # EN/RU: CMake trees and probe / сборка и модуль проверки.
out=${3:-"$root/out"}                         # EN/RU: Product root / папка установки.
timeout=${4:-45}                              # EN/RU: Seconds for a launch / секунд на запуск.

if [[ $(uname -s) != Linux || $(uname -m) != "$arch" ]]; then
    printf 'Expected Linux %s, running %s\n' "$arch" "$(uname -sm)" >&2
    exit 2
fi
case "$arch" in
    x86_64) machine=62 ;;
    aarch64) machine=183 ;;
    riscv64) machine=243 ;;
    *) printf 'Unsupported target %s\n' "$arch" >&2; exit 2 ;;
esac

# EN: The SDL replay interposes the shared library. An SDK can also be supplied by the caller.
# RU: Сценарий SDL перехватывает вызовы динамической библиотеки. SDK можно указать извне.
export SDL2_DIR=${SDL2_DIR:-"/usr/lib/$(cc -print-multiarch)/cmake/SDL2"}
if [[ ! -d "$SDL2_DIR" ]]; then
    printf 'Missing shared SDL2 SDK at %s\n' "$SDL2_DIR" >&2
    exit 2
fi
python3 ide/tests/check_inspector_shelf.py
python3 ide/tests/test_installed_timing.py
./build-workspace.sh --projects desktop-ide --build-root "$build" --out "$out" --jobs "${JOBS:-4}"
read -r -a flags <<<"$(sdl2-config --cflags)"
cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-installed-svg.c -o "$build/installed-svg.so" -ldl
disvm="$out/disvm-runtime/disvm"          # EN/RU: Installed Dis runtime / установленный DisVM.
player="$out/flashvm/flashvm_styx_player" # EN/RU: Paired player / парный плеер.

# EN: Reject a host tool or probe accidentally staged in place of a target ELF.
# RU: Исключить случайную подмену целевого ELF программой или модулем хоста.
python3 - "$machine" "$disvm" "$player" "$build/installed-svg.so" <<'PY'
from pathlib import Path
import sys

for path in sys.argv[2:]:
    with Path(path).open("rb") as stream:
        header = stream.read(20)
    if header[:6] != b"\x7fELF\x02\x01" or int.from_bytes(header[18:20], "little") != int(sys.argv[1]):
        raise SystemExit(f"Wrong ELF target for {path}")
    print(f"PASS ELF64 machine {sys.argv[1]} for {path}", flush=True)
PY
test -f "$out/desktop-ide/default-as3"
python3 tools/test_desktop_selection.py "$out"
python3 ide/tests/check_global_help.py "$out/desktop-ide-as3/help"
python3 ide/tests/check_global_help_ui.py "$out" --timeout "$((timeout * 3))"
if ! readelf -d "$player" | grep 'NEEDED.*libSDL2'; then
    printf 'The installed player needs a shared SDL2 build for this replay.\n' >&2
    exit 2
fi
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy python3 ide/tests/check_installed_svg_startup.py \
    --disvm "$disvm" --player "$player" --as2 "$out/desktop-ide" --as3 "$out/desktop-ide-as3" \
    --native-events "$build/installed-svg.so" --launcher --gestures --repeats 1 --timeout "$timeout"
python3 ide/tests/check_brush_admission.py --disvm "$disvm" \
    --limbo "$build/disvm-runtime/own-limbo/limbo_dis" --modules "$out/desktop-ide-as3"

# EN: The stop/resume probe controls the native Dis child on Linux, outside QEMU.
# RU: Проверка с остановкой и продолжением управляет нативным дочерним Dis вне QEMU.
if [[ "$arch" != riscv64 ]]; then
    python3 ide/tests/check_viewer_bytes.py --disvm "$disvm" \
        --limbo "$build/disvm-runtime/own-limbo/limbo_dis" --modules "$out/desktop-ide-as3"
    python3 disVM/runtime/test_migration_source.py "$disvm" \
        "$build/disvm-runtime/own-limbo/limbo_dis" "$root/disVM/upstream/module"
    python3 disVM/runtime/test_migration_resume.py "$disvm" \
        "$build/disvm-runtime/own-limbo/limbo_dis" "$root/disVM/upstream/module"
    python3 disVM/runtime/test_migration_resources.py "$disvm" \
        "$build/disvm-runtime/own-limbo/limbo_dis" "$root/disVM/upstream/module"
    PYTHONPATH="$root/lib/styxrpc/tests/flashvm${PYTHONPATH:+:$PYTHONPATH}" \
        python3 ide/tests/check_paired_watch.py --disvm "$out/disvm-runtime" --player "$player" \
        --assets "$out/desktop-ide" --limbo "$build/disvm-runtime/own-limbo/limbo_dis" \
        --as2 "$build/as2/view/as2_viewc" --fir "$build/fir" --swl "$build/linker/swl"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-report.c -o "$build/as3-report.so" -ldl
    python3 ide/tests/check_as3_crash_report.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/as3-report.so"
    cmake --build "$build/vm" --target flashvm_tests_movie_preview_layers --parallel "${JOBS:-4}"
    "$build/vm/flashvm_tests_movie_preview_layers"
    python3 ide/tests/check_as3_scene_art.py "$out" --as2-test-motion
    python3 ide/tests/check_as3_course.py "$out/disvm-runtime" "$build/disvm-runtime/own-limbo/limbo_dis"
    PYTHONPATH=ide/tests python3 -c 'import sys; from check_as3_library import installed_model; installed_model(*sys.argv[1:])' "$out" "$build"
    python3 ide/tests/check_as3_desktop_camera.py "$out"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario wide --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario scene
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario ink
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario pen
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario selection
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario drawing
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario outline
    python3 ide/tests/check_as3_editor_keys.py "$out" --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario text-scroll
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario source-gutter --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario movie-source --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario movieclip-lesson --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario api-context --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario completion-resize --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario debug-session --timeout "$timeout"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-bound-debug.c -o "$build/bound-debug.so" -ldl
    python3 ide/tests/check_as3_bound_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/bound-debug.so" --timeout "$timeout"
    python3 ide/tests/check_as3_bound_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/bound-debug.so" --timeline --timeout "$timeout"
    python3 ide/tests/check_as3_bound_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/bound-debug.so" --nested --timeout "$timeout"
    python3 ide/tests/check_as3_bound_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/bound-debug.so" --nested-reopen --timeout "$timeout"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-playback.c -o "$build/movie-watch.so" -ldl
    python3 ide/tests/check_as3_desktop_playback.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/movie-watch.so" --watch --timeout "$timeout"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-launch.c -o "$build/movie-launch.so" -ldl
    python3 ide/tests/check_as3_movie_launch.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/movie-launch.so" --timeout "$timeout"
    python3 ide/tests/check_as3_movie_launch.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/movie-launch.so" \
        --editor-debug-bar --timeout "$timeout"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-dis-debug.c -o "$build/dis-watch.so" -ldl
    python3 ide/tests/check_as3_desktop_dis_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/dis-watch.so" \
        --editor-debug-bar --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_dis_debug.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/dis-watch.so" --watch-pages \
        --inspector-shelf --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario terminal-scroll
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario object-editor --timeout "$timeout"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario object-editor --object-brush-undo --timeout "$((timeout * 2))"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario object-editor --object-brush-redo --timeout "$((timeout * 2))"
    python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario object-editor --object-canvas --timeout "$((timeout * 2))"
    python3 ide/tests/check_as3_stale_brush_snapshot.py "$out" --timeout "$((timeout * 2))"
    python3 ide/tests/check_as3_nested_brush.py "$out" --timeout "$((timeout * 2))"
    python3 ide/tests/check_as3_nested_close.py "$out" --timeout "$((timeout * 2))"
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-window-close.c -o "$build/window-close.so" -ldl
    python3 ide/tests/check_as3_window_close.py --disvm "$disvm" --player "$player" \
        --assets "$out/desktop-ide-as3" --native-events "$build/window-close.so" --timeout "$timeout"
fi
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario chrome --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario source-flow --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario onion --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario mixed-keys --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario timing --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario frame-source --timeout "$timeout"
cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-source-tabs.c -o "$build/source-tabs.so" -ldl
tab_menu=()
if [[ "$arch" != riscv64 ]]; then
    cc -std=c99 -shared -fPIC "${flags[@]}" ide/tests/paired-sdl-as3-tab-menu.c -o "$build/tab-menu.so" -ldl
    tab_menu=(--menu-events "$build/tab-menu.so")
fi
python3 ide/tests/check_as3_source_tabs.py "$out" --build "$build" --native-events "$build/source-tabs.so" \
    --timeout "$timeout" "${tab_menu[@]}"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario library-place --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario image-import --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario library-removal --timeout "$timeout"
PYTHONPATH=ide/tests python3 -c 'import sys; from check_as3_library import installed_update_model; installed_update_model(*sys.argv[1:])' "$out" "$build"
PYTHONPATH=ide/tests python3 -c 'import sys; from check_as3_library import installed_mask_model; installed_mask_model(*sys.argv[1:])' "$out" "$build"
python3 ide/tests/check_as3_scene_mask.py "$out" --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario library-update --timeout "$timeout"
python3 ide/tests/check_as3_desktop_camera.py "$out" --scenario scene-navigation --timeout "$timeout"
