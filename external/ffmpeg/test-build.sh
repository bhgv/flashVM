#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Build and verify the actual linked source SDK with the chosen CMake.
# RU: Собрать и проверить связанный SDK из исходников выбранным CMake.
set -euo pipefail

root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
build=${1:?build directory required}
profile=${2:-default}
generator=${3:-Unix Makefiles}
desktop=${4:-OFF}
cmake=${CMAKE:-cmake}
ctest=${CTEST:-ctest}
jobs=${JOBS:-4}

case "$profile" in
    default) defs="$root/flashVM/DEFS.txt" ;;
    *) defs="$root/flashVM/cmake/profiles/$profile.defs" ;;
esac
test -f "$defs"
git -C "$root" submodule update --init external/ffmpeg/upstream
test "$(git -C "$root/external/ffmpeg/upstream" rev-parse HEAD)" = f1e3a2bf7a2f2cde936d1ed97f09a26853d20125
mkdir -p "$build"
cd "$build"
"$cmake" --version
"$cmake" -G "$generator" "$root/flashVM" -DCMAKE_BUILD_TYPE=Release \
    "-DFVM_DEFS_FILE=$defs" -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF \
    "-DFVM_BUILD_DESKTOP_FRONTEND=$desktop" "-DFVM_ENABLE_SDL_AUDIO=$desktop" \
    "-DFVM_FFMPEG_JOBS=$jobs"
for target in flashvm_tests_screen2_key flashvm_tests_ffmpeg_sdk flashvm_tests_multimedia_ffmpeg flashvm_tests_avm1_flv_audio flashvm_tests_swf_embedded_video; do
    "$cmake" --build . --target "$target" -- "-j$jobs"
done
"$ctest" -V -R '^flashvm_tests_(screen2_key|ffmpeg_sdk|multimedia_ffmpeg|avm1_flv_audio|swf_embedded_video|player_movie_generation)$'
if [[ "$desktop" == ON ]]; then
    "$cmake" --build . --target flashvm_player -- "-j$jobs"
    ./frontend/flashvm_player --help
fi
# EN: Ensure the six installed libraries exist and no dynamic FFmpeg is linked.
# RU: Проверить наличие шести архивов и отсутствие динамического FFmpeg.
for component in avdevice avformat avcodec swresample swscale avutil; do
    test -s "external/ffmpeg/sdk/lib/lib$component.a"
done
if ldd ./flashvm_tests_ffmpeg_sdk | grep -Eq 'lib(avdevice|avformat|avcodec|swresample|swscale|avutil)\.so'; then
    printf '%s\n' 'Unexpected dynamically linked system FFmpeg' >&2
    exit 1
fi
