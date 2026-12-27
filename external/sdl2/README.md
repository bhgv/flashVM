# SDL2 source builds

Normal CMake builds prefer the initialized `upstream` submodule. If it is
empty, they download the official SDL2 2.32.10 source archive for the same
release revision into the build cache. The verified source directory is reused
on repeat builds. The official GitHub release is a mirror of the pinned archive;
CMake without HTTPS can optionally retry through system curl, without changing
certificate or SHA-256 verification. `SDL2_DIR` still selects a prepared external SDK.

Обычная сборка CMake использует подмодуль `upstream`, если он заполнен.
Иначе она скачивает в кэш исходники того же выпуска SDL2 2.32.10. При следующих
сборках исходники берутся из кэша. Официальный GitHub release — зеркало
закреплённого архива; CMake без HTTPS может повторить загрузку через системный
curl с прежними проверками сертификата и SHA-256. Готовый SDK можно указать
через `SDL2_DIR`.

## Wayland

SDL2 needs a `wayland-scanner` that runs on the build host and generates code
for the target Wayland headers. The build checks the generated calls against
the headers in SDL2's include search order. This also covers prerelease scanners
such as 1.19.91, which generate marshal flags calls. The build tries
`WAYLAND_SCANNER`, the scanner reported by `pkg-config`, and the one on the
host search path. It regenerates the protocol files when the scanner changes.
If the Wayland SDK is present and no scanner is compatible, this build omits the
Wayland driver and includes the other detected drivers, such as X11. CMake
3.10.2 is supported.

If the SDL2 compiler still rejects marshal flags in a generated protocol,
`build-workspace.sh` retries once with `SDL_WAYLAND=OFF` in that build directory.
After fixing the SDK, set `SDL_WAYLAND=ON` in the same CMake cache to retry Wayland.

SDL2 нужен `wayland-scanner`, который запускается на машине сборки и генерирует
код для целевых заголовков Wayland. Сборка проверяет сгенерированные вызовы
по заголовкам в том же порядке поиска, что и компилятор SDL2. Проверка
учитывает предварительные выпуски вроде 1.19.91, где уже появляются вызовы
marshal flags. Сборка пробует `WAYLAND_SCANNER`, сканер из `pkg-config` и
сканер из путей машины сборки. При смене сканера файлы протоколов генерируются
заново. Если Wayland SDK
найден и совместимый сканер отсутствует, в сборку входят другие обнаруженные
драйверы, например X11. Поддерживается CMake 3.10.2.

Если компилятор SDL2 всё же выдаёт ошибку marshal flags в сгенерированном
протоколе, `build-workspace.sh` один раз повторяет сборку с `SDL_WAYLAND=OFF`
в том же каталоге. После исправления SDK можно вернуть `SDL_WAYLAND=ON`
в кэше CMake этого каталога.

# Legacy desktop SDK helper

`bootstrap.json` records the exact upstream SDL2 and ALSA Git revisions and the
SHA-256 hashes of the X.org header archives used by `tools/sdl2/ensure_sdk.py`.
SDL2 2.30.0 matches the version used by the earlier Android playback work.

A working installed SDL2 SDK is preferred. Otherwise the workspace downloads and
builds the pinned sources under its build directory, without system installation.
On Linux it can supply missing X11 and ALSA development headers while using the
platform's existing X11/ALSA runtime libraries. Only headers and licenses are
extracted from the X.org archives. Archives are bounded, verified and extracted
without following symbolic links or parent-directory paths.

The resulting SDL library is static; OS display/audio runtime libraries remain
platform dependencies. The SDK probe records compiled video/audio drivers and
licenses are included in installed player packages. A compiled driver or SDL dummy
test does not establish that a physical window/audio device worked on a machine.

Use `--no-player` for an explicit console-only build that needs no SDL bootstrap.
Upstream sources remain outside tracked source files in the build cache; this
folder contains provenance and the SDL license, not a full third-party checkout.
