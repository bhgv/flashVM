# Static FFmpeg SDK / Статический SDK FFmpeg

The optional MEDIA profile builds pinned FFmpeg 6.1.6 from the
[repository source checkout](../../../external/README.md). CMake uses the
target compiler, archive tools and sysroot. The player calls the libraries
directly.

```sh
git submodule update --init --recursive
cmake -S flashVM -B build-media -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/media.defs"
cmake --build build-media --parallel
ctest --test-dir build-media --output-on-failure
```

The source build uses CMake 3.26+, a POSIX shell and GNU Make. For Windows use a
MinGW toolchain with the matching shell and Make, or run CMake from an MSVC
developer environment that also has those GNU tools. For macOS, set
`CMAKE_OSX_ARCHITECTURES` to one architecture per build. For Android, use the
NDK toolchain file, ABI and API level. See the [Android build](../../frontend/android/README.md).

`FVM_FFMPEG_JOBS` controls parallelism within FFmpeg. Use
`FVM_FFMPEG_CONFIGURE_FLAGS` for additional target-specific configure
arguments. `FVM_FFMPEG_ROOT` selects an already built target SDK with
`include/` and `lib/`. `FVM_FFMPEG_SYSTEM_LIBRARIES` supplies additional
target system libraries or frameworks required by such an SDK.

The bounded build enables the avdevice, avformat, avcodec, swresample,
swscale and avutil libraries and a subset of file demuxers and software
decoders for Flash media. Linux also enables V4L2 input. Programs, external
library autodetection, FFmpeg network protocols and GPL/nonfree options are
disabled. Distributors must preserve FFmpeg's upstream notices and comply
with the LGPL for their final distribution.

С ключом `MEDIA` CMake собирает FFmpeg из корневой `external/ffmpeg` для
выбранного SDK. Для Windows нужен POSIX shell и GNU Make вместе с SDK
MinGW или окружением разработчика MSVC. Для macOS собирайте отдельный SDK
для каждой архитектуры. Для Android передайте toolchain NDK, ABI и API.
При необходимости `FVM_FFMPEG_ROOT` выбирает готовый статический SDK 6.1.
[Руководство по мультимедиа](../../doc/MULTIMEDIA_BRIDGES.md).
