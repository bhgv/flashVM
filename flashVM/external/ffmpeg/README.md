# Bundled static FFmpeg SDK

[Русская версия](README.ru.md) · [Multimedia API](../../doc/MULTIMEDIA_BRIDGES.md) · [Bundled sources](../../../external/README.md).

The normal FlashVM profile selects `MEDIA` in [DEFS.txt](../../DEFS.txt).
The build compiles FFmpeg 6.1.6 from the pinned Git submodule
`external/ffmpeg/upstream` (commit
`f1e3a2bf7a2f2cde936d1ed97f09a26853d20125`).
It links the target's static SDK directly; no system FFmpeg binary or development
package is selected implicitly. The source checkout is not modified during
compilation, and the SDK is installed only under the build directory.

## Build and test

From the repository root, initialize the source checkout once, then build:

```sh
git submodule update --init external/ffmpeg/upstream
python3 build_menu.py
```

The workspace menu also initializes this submodule if a selected MEDIA profile
requires it. A CMake-only build uses the same recipe; the commands below work
with **CMake 3.10**, POSIX shell and GNU Make:

```sh
ROOT="$PWD"
mkdir -p build-media
cd build-media
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/media.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_FFMPEG_JOBS=4
cmake --build . --target flashvm_tests_ffmpeg_sdk -- -j4
cmake --build . --target flashvm_tests_multimedia_ffmpeg -- -j4
ctest --output-on-failure -R '^flashvm_tests_(ffmpeg_sdk|multimedia_ffmpeg)$'
```

The first test prints the linked FFmpeg version and checks decoder registration;
the second executes the actual file decode bridge. The default profile adds
graphics, fonts and other project components; `media` is a small headless
multimedia configuration. For a graphical JIT player choose `--vm-profiles
player-media`. Existing `agg`, `player`, `minimal`, `minimal-jit` and
`text-jit` profiles retain NO_MEDIA, which requires no FFmpeg sources or
libraries. The public custom multimedia bridge still works in those profiles.

`FVM_FFMPEG_JOBS` controls GNU Make parallelism inside FFmpeg.
`FVM_FFMPEG_CONFIGURE_FLAGS` accepts explicit additional configure arguments
as a CMake list. `FVM_FFMPEG_ROOT` selects a separately supplied **target**
static SDK prefix (includes and archives); it does not fall back to the system.
`FVM_FFMPEG_SYSTEM_LIBRARIES` lists extra target system libraries for an
explicit SDK or cross configuration.

To create a separate SDK without compiling the entire VM, use the same recipe:

```sh
python3 flashVM/external/ffmpeg/build.py --prefix "$PWD/build/ffmpeg-sdk-install" --jobs 4
```

The helper does not download the former 6.1.2 archive. It requires the pinned
submodule and works with Python 3.7. It invokes CMake with the target
`fvm_ffmpeg_sdk`.

## Codecs and limits

The linked libraries are avdevice, avformat, avcodec, swresample, swscale and
avutil. The selected file decoders include PCM, SWF ADPCM, MP3, AAC, Nellymoser,
Sorenson Spark, H.263, VP6/VP6A, ScreenVideo 1/2, H.264, raw video, BMP, PPM,
PNG and Vorbis. ScreenVideo and PNG use the project's own static zlib.
Linux includes Video4Linux2 input when supported by the target headers.

This is a decoder SDK, not a full command-line encoder distribution. Ordinary
SWF audio examples generate their own PCM/ADPCM data without FFmpeg. Optional
video encoding recipes may explicitly use a tool with FLV and libmp3lame support;
the workspace does not automatically invoke a random system encoder.
Speex, other codecs, actual capture devices and each additional target SDK
require separate validation. The default recipe disables network protocols,
external library autodetection, GPL and nonfree options. Native VM/DisVM
networking and host-supplied media callbacks are independent.

For Windows the FFmpeg configure/Make step requires a matching POSIX shell,
GNU Make and target compiler. For Apple builds choose one architecture per SDK;
for Android supply NDK toolchain, ABI and API level. No cross-target acceptance
is implied by a Linux build. The explicit NO_MEDIA profiles remain available.

Observe the upstream LGPL requirements for distributing a statically linked
application; keep FFmpeg's notices and corresponding source. Neither the SDK
archives, nor generated movies, nor compiled programs belong in Git.
