#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Build and verify one complete Linux network provider with the chosen CMake.
# RU: Собрать и проверить один полный сетевой провайдер Linux заданным CMake.
set -euo pipefail

root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
build=${1:?build directory required}
provider=${2:?curl or socket required}
profile=${3:-player-jit}
cmake=${CMAKE:-cmake}
ctest=${CTEST:-ctest}
jobs=${JOBS:-4}

defs="$root/flashVM/cmake/profiles/$profile.defs"
test -f "$defs"
# EN: Use only initialized source pins; the native test server creates temporary
# certificates using the openssl executable, not a dynamically linked TLS SDK.
# RU: Использовать только инициализированные исходники; тестовый сервер создаёт
# временные сертификаты программой openssl, а не динамической библиотекой TLS.
command -v openssl >/dev/null
subs=(external/aws-lc/upstream external/librtmp/upstream external/sdl2/upstream)
options=(-DFVM_BUILD_EXAMPLES=OFF -DFVM_PLAYER_HTTP=OFF -DFVM_PLAYER_SOCKET_HTTP=OFF -DFVM_PLAYER_SOCKET_TLS=OFF)
targets=(flashvm_player flashvm_redirect_client flashvm_load_monitor fvm_player_movies flashvm_tests_avm2_timeline)
common='^flashvm_(player_http|http_cross_domain|rtmp_(sessions|ipv6|tls)|netconnection_http|root_unload_tls)_(interpreter|jit)$|^flashvm_(redirect_(http|tls)|load_monitor(_tls)?)$'
case "$provider" in
    curl)
        subs+=(external/curl/upstream)
        options+=(-DFVM_PLAYER_HTTP=ON)
        targets+=(flashvm_cancel_curl_client flashvm_frontend_bundled_network_sdk)
        filter="$common|^flashvm_(cancel_curl|frontend_bundled_network_sdk)$"
        minimum_tests=19
        ;;
    socket)
        options+=(-DFVM_PLAYER_SOCKET_HTTP=ON -DFVM_PLAYER_SOCKET_TLS=ON -DFVM_BUILD_EXAMPLES=ON)
        targets+=(flashvm_socket_url flashvm_socket_client flashvm_cancel_client flashvm_example_socket_loading)
        filter="$common|^flashvm_(socket_(url|http|tls)|cancel_http)$|^flashvm_async_tls_(interpreter|jit)$"
        minimum_tests=24
        ;;
    *) printf 'Unknown network provider: %s\n' "$provider" >&2; exit 1 ;;
esac
if grep -qx MEDIA "$defs"; then
    subs+=(external/ffmpeg/upstream)
fi
git -C "$root" submodule update --init "${subs[@]}"
for path in "${subs[@]}"; do
    test "$(git -C "$root/$path" rev-parse HEAD)" = "$(git -C "$root" rev-parse "HEAD:$path")"
done
mkdir -p "$build"
cd "$build"
"$cmake" --version
"$cmake" "$root/flashVM" -DCMAKE_BUILD_TYPE=Release "-DFVM_DEFS_FILE=$defs" \
    -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_TESTS=ON -DFVM_BUILD_DESKTOP_FRONTEND=ON \
    -DFVM_ENABLE_SDL_AUDIO=ON -DFVM_PLAYER_RTMP_LOOPBACK=OFF \
    -DFVM_PLAYER_RTMP_SESSIONS=ON -DFVM_PLAYER_RTMP_TLS=ON "-DFVM_FFMPEG_JOBS=$jobs" "${options[@]}"
for target in "${targets[@]}"; do
    "$cmake" --build . --target "$target" -- "-j$jobs"
done
./frontend/flashvm_player --version | tee network-features.txt
grep -F "network_provider=$provider http=yes https=yes" network-features.txt
grep -F 'rtmp_sessions=yes' network-features.txt
grep -F 'rtmp_tls=yes' network-features.txt
grep -F 'jit_backend=available' network-features.txt
# EN: No skipped tests count as the oldest-CMake acceptance. Check the selection
# too, because CTest 3.10 has no --no-tests=error option.
# RU: Пропущенные тесты не считаются приёмкой старого CMake. Проверить выборку
# также: у CTest 3.10 нет ключа --no-tests=error.
"$ctest" -N -R "$filter" | tee network-selection.txt
selected=$(sed -n 's/^Total Tests: //p' network-selection.txt)
if [ "${selected:-0}" -lt "$minimum_tests" ]; then
    printf 'Missing required tests: selected %s, expected at least %s\n' "${selected:-0}" "$minimum_tests" >&2
    exit 1
fi
"$ctest" --output-on-failure -R "$filter" -j2 | tee network-tests.txt
grep -F '100% tests passed' network-tests.txt
if grep -Eiq 'Skipped|Not Run' network-tests.txt; then
    printf '%s\n' 'Required network regression skipped' >&2
    exit 1
fi
# EN: Inspect direct dependencies, not libraries loaded by a system driver.
# RU: Проверить прямые зависимости, а не библиотеки системного драйвера.
if readelf -d ./frontend/flashvm_player | grep -Eq 'NEEDED.*lib(curl|ssl|crypto|rtmp|avdevice|avformat|avcodec|swresample|swscale|avutil)\.so'; then
    printf '%s\n' 'Unexpected dynamically linked system network/media SDK' >&2
    exit 1
fi

# EN: Independently exercise native AVM2 JIT, including both ASC optimization
# modes, on the same VM linked with the selected source SDK.
# RU: Независимо испытать нативный JIT AVM2 в обоих режимах оптимизации ASC
# на той же VM, собранной с выбранным SDK из исходников.
asc_dir="$root/flashVM/tests/fixtures/avm2/swf10"
ruffle=$(PYTHONPATH="$asc_dir" python3 -c 'from prepare_asc import prepare; print(prepare(None))')
python3 "$asc_dir/run_asc_trace.py" --runner "$PWD/flashvm_tests_avm2_timeline" \
    --ruffle "$ruffle" --swf-version 10 \
    "$root/flashVM/examples/actionscript/swf10_shader_integer/ShaderIntegerMovie.as" | tee network-jit.txt
test "$(grep -Ec 'mode 1 on .* 0 native entries' network-jit.txt)" = 2
test "$(grep -Ec 'mode 2 on .* [1-9][0-9]* native entries' network-jit.txt)" = 2
