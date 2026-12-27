# Source-built HTTP(S), RTMP and RTMPS with CMake 3.10

[Русский](NETWORK_BUILD.ru.md) · [Bundled dependencies](README.md) · [Workspace build](../BUILDING.md)

FlashVM has two mutually exclusive HTTP providers: the bundled libcurl transport
and the native C socket transport. On desktop Linux, either can be combined with
librtmp persistent sessions and certificate-verifying RTMPS. Both use the same
player host and the existing interpreter/JIT; no duplicate script runtime or
browser plugin is introduced. Use the `player-media` profile to include the
pinned FFmpeg SDK for audio/video, or `player-jit` for a smaller network test.

## What the build needs

- CMake **3.10** or newer, a target C/C++ toolchain and its normal build tool.
  The commands below use the original 3.10 syntax and Unix Makefiles.
- The git source pins for SDL2, libcurl, AWS-LC, librtmp and optionally FFmpeg.
  On Linux the chooser is generated from AS3 with the pinned ASC tool and Java;
  Python 3 is used for source-derived fixtures. Test certificates use the host
  `openssl` command only; the player's TLS implementation is **static AWS-LC**.
- On Windows, the bundled curl uses Schannel. macOS uses AWS-LC with the native
  trust store; Android uses its certificate directory. Persistent RTMP/RTMPS is
  currently a Linux desktop adapter; the legacy curl RTMP loopback selector
  still requires an explicitly supplied old curl SDK exposing RTMP.

From the repository root:

```sh
git submodule update --init external/sdl2/upstream external/curl/upstream \
  external/aws-lc/upstream external/librtmp/upstream external/ffmpeg/upstream
mkdir -p build-network
(cd build-network && cmake ../flashVM -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/player-media.defs" \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_ENABLE_SDL_AUDIO=ON \
  -DFVM_PLAYER_HTTP=ON -DFVM_PLAYER_RTMP_SESSIONS=ON -DFVM_PLAYER_RTMP_TLS=ON)
cmake --build build-network --target flashvm_player -- -j4
build-network/frontend/flashvm_player --version
```

The metadata must include `network_provider=curl http=yes https=yes`,
`rtmp_sessions=yes`, `rtmp_tls=yes` and `jit_backend=available` on supported
native JIT hosts. Actual protocol tests, not metadata alone, demonstrate
network operation. To choose the native socket backend, replace
`-DFVM_PLAYER_HTTP=ON` with `-DFVM_PLAYER_HTTP=OFF`,
`-DFVM_PLAYER_SOCKET_HTTP=ON -DFVM_PLAYER_SOCKET_TLS=ON`; use a separate build
folder or reconfigure the existing one with all three settings.

## Compatibility mechanism

The [curl adapter](curl/PrepareSources.cmake) checks the pinned upstream
CMakeLists hash and stages an unchanged source copy under the build directory.
It converts `list(PREPEND ...)` to `list(INSERT ... 0 ...)` and adjusts only the
ordering of diagnostic feature lists. For old CMake, upstream examples (not
FlashVM examples) are excluded, shared/object-library arrangements unsupported
by the original generator are avoided, and the static build options are given
as cache entries because pre-CMP0077 `option()` does not honor normal parent
variables. No curl code, protocol, certificate check, CA policy or dependency
revision is modified. On CMake 3.18+ the upstream build description is used.
Both original and build-local curl public header directories are marked SYSTEM
for compiler diagnostics: on MinGW/LLP64 curl_off_t uses a vendor extension,
while the VM and its C host retain strict C90.
The [AWS-LC](aws-lc/CMakeLists.txt) and [librtmp](librtmp/CMakeLists.txt)
wrappers build their pinned sources directly. The [TLS bridge setup](Dependencies.cmake)
uses CMake 3.10's source `COMPILE_FLAGS` to compile only the two AWS-LC host
adapters with the newer C header language mode. The rest of the VM retains
C90/C++98. The macOS speech adapter selects Apple Clang Objective-C++ for `.mm`
sources even on CMake versions without a dedicated OBJCXX language.
For Apple SDL2, [the source adapter](sdl2/PrepareAppleSources.cmake) converts
strong and weak framework expressions (formerly requiring CMake 3.24) into
the equivalent Clang linker flags while preserving feature detection.
Run the 20-entry source check with:

```sh
mkdir -p build-sdl2-apple-check
(cd build-sdl2-apple-check && cmake ../external/tests/sdl2-apple)
```

This validates the translation, not a native macOS build.

## Reproduce the network suite on Linux

The [test driver](tests/network-build.sh) builds the actual player, SDK identity
probe and transport clients, runs loopback HTTP/HTTPS, RTMP/RTMPS, TLS certificate
and downgrade rejection, redirects, cancellation, and interpreter/JIT cases.
It also compiles and executes the integer ShaderJob SWF with and without ASC
optimization, checking native JIT entry counts independently of the transport.
It fails if required tests are skipped and checks that no system network/media
SDK is dynamically linked directly into the executable. It writes diagnostics
only to the build directory. No generated SWF, certificate, archive or executable
is added to Git.

```sh
CMAKE=/path/to/cmake CTEST=/path/to/ctest JOBS=4 \
  bash external/tests/network-build.sh /tmp/flashvm-net-curl curl player-media
CMAKE=/path/to/cmake CTEST=/path/to/ctest JOBS=4 \
  bash external/tests/network-build.sh /tmp/flashvm-net-socket socket player-jit
```

Use CMake/CTest 3.10.3 for baseline acceptance. The [CI workflow](../.github/workflows/network-cmake310.yml)
selects that exact release; it also defines the Intel Windows and macOS compile
and SDK identity checks and native ARM64 CMake bootstrap. These jobs are not a
claim of physical audio, microphone or display acceptance; see the
[limitations log](../flashVM/doc/SWF_HOST_LIMITS.md) for verified scope and open
platform checks.
