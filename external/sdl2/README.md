# SDL2 source builds

Normal CMake builds prefer the initialized `upstream` submodule. If it is
empty, they download the official SDL2 2.32.10 source archive for the same
release revision into the build cache. The verified source directory is reused
on repeat builds. `SDL2_DIR` still selects a prepared external SDK.

Обычная сборка CMake использует подмодуль `upstream`, если он заполнен.
Иначе она скачивает в кэш исходники того же выпуска SDL2 2.32.10. При следующих
сборках исходники берутся из кэша. Готовый SDK можно указать через `SDL2_DIR`.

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
