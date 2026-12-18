# Linux/musl cross-builds with Zig

[Русский](CROSS_LINUX_ZIG.ru.md) · [platform acceptance](PLATFORM_VALIDATION.md)

The standalone [toolchain](../cmake/toolchains/zig-linux.cmake) selects one explicit
Linux target. The target and QEMU executable names for the six AVM2 ABIs are
listed in [the playback check](#run-avm2-and-background-gc-under-qemu).
It uses `zig cc`, `zig c++`, `zig ar` and `zig ranlib`; no host GCC archive tool or
shell wrapper is required. Public headers remain C89, implementation C++98.
The default executable link is static; the minimal profile needs no SDL SDK.
This is a Linux/musl build, **not** an Android/Bionic, Windows or macOS build.
Those platforms need their own NDK/toolchain/SDK; see the existing platform guide.

Install a complete Zig distribution for the **build host**, CMake, a supported
build generator (Make or Ninja) and Python 3 for the optional fixture check.
Use the absolute path to the installed Zig executable, retaining its adjacent
standard library. The SWF 9 suite below uses Zig 0.15.2 and CMake 3.31.10.
A first build compiles Zig's target
C/C++ runtimes and can take longer than subsequent builds. Keep caches writable.
Commands below start **inside the detached `flashVM/` component** and do not
require sibling compiler/linker repositories. Carry the common MIT license when
redistributing a detached component.

## Build the complete minimal core and selected programs

Replace `/opt/zig/zig` with the actual absolute executable. Use a separate build
directory for every target, compiler installation and feature profile.

```sh
cmake -S . -B build-arm64-musl \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/zig-linux.cmake \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig \
  -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=ON \
  -DFVM_BUILD_REFERENCE_RUNNER=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-arm64-musl --parallel 4 --target \
  flashvm_reference_swf \
  flashvm_tests_swf_stream_output_segments \
  flashvm_tests_movieclip_playback_info \
  flashvm_examples_multimedia_swf_stream_main
```

The programs link the actual `libflashvm.a` and bundled static zlib; they are not
single-file compile probes. `minimal.defs` disables graphics, fonts, image codecs,
SQLite and media adapters while retaining the VM, SWF loader and native OS ports.
The stream tutorial's prepared PCM conversion does not need a physical device.
Use `riscv64-linux-musl` with a new `build-riscv64-musl` directory for RISC-V64.
For x86-64/musl select `x86_64-linux-musl` and another directory.

Missing/relative compiler paths, directories in place of executables and unsupported
or missing targets stop configuration. Changing either explicit Zig input in an
existing cache also stops configuration; create a fresh build directory. Manually
overriding CMake compiler/target flags defeats this toolchain's intended contract.
Do not mix host and target headers/libraries. Executable discovery uses the host;
include/library/package searches use the configured target roots. For additional
SDKs supply explicit target-built package locations and `CMAKE_FIND_ROOT_PATH`.

## Check the toolchain independently

```sh
python3 scripts/check_zig_linux_toolchain.py \
  --zig /opt/zig/zig --target aarch64-linux-musl \
  --work /tmp/flashvm-arm64-toolchain-check
```

The output directory must be absent or empty. `--cmake` selects a CMake executable.
The check copies only the toolchain into a detached path containing spaces, builds
a strict C89 static library and C++98 exception-using executable, checks the archive
signature and ELF CPU/type/program headers, then checks repeated configuration,
rejected target/compiler changes and invalid inputs. It **does not execute** that executable.
Logs/generated sources stay in the selected directory, outside tracked source.
A correct ELF header is build evidence, not proof of working target instructions,
OS services, audio, networking or devices.

## Build and link the SDL player for ARM64

Use a separate, unchanged SDL 2.30.0 source distribution at `/opt/src/SDL2`.
The [initial SDK cache](../cmake/sdk/sdl2-linux-dummy.cmake) selects a static,
dummy-audio/dummy-video SDK without host graphics/audio dependencies. This is
for build/link validation and software/dummy execution, not physical devices.
The paths below are examples: choose writable absolute build/install locations.

```sh
cmake -S /opt/src/SDL2 -B /tmp/sdl-arm64-build \
  -C "$PWD/cmake/sdk/sdl2-linux-dummy.cmake" \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/zig-linux.cmake" \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DCMAKE_INSTALL_PREFIX=/tmp/sdl-arm64-sdk -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/sdl-arm64-build --target install --parallel 4
cmake -S . -B build-player-arm64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/zig-linux.cmake \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-jit.defs" \
  -DSDL2_DIR=/tmp/sdl-arm64-sdk/lib/cmake/SDL2 \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_ENABLE_SDL_AUDIO=ON \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-player-arm64 --target flashvm_player --parallel 4
```

The player binary is `build-player-arm64/frontend/flashvm_player`.
This profile uses bundled static AGG rasterization, omits fonts/image codecs/SQLite
and enables JIT selection. Optional HTTP/TLS providers remain off. Actual ARM64 JIT
execution must be checked separately; compiling a backend does not execute it.
With this SDK a real target can use `SDL_VIDEODRIVER=dummy` and
`SDL_AUDIODRIVER=dummy` with the [player's finite-run options](../frontend/README.md).
For physical X11/Wayland/audio output build a separate target SDK with the actual
system's headers, libraries and enabled drivers; do not reuse this dummy SDK as
evidence of native window/device support. Keep SDL's upstream notices with SDKs.

## Execute on the selected target

Copy executable files and inputs to a compatible Linux target, preserve/set their
executable permissions, and run there. For example:

```sh
./flashvm_tests_swf_stream_output_segments
./flashvm_tests_movieclip_playback_info
./flashvm_examples_multimedia_swf_stream_main converted.pcm --convert
```

Use the tutorial's [documented arguments and PCM checks](../examples/multimedia/swf_stream/README.md).
The reference runner needs an explicit SWF input; see [reference checks](SWF_REFERENCE_RUNNER.md).
Never run a foreign binary on the build host as a substitute for target acceptance.
An explicitly installed emulator can be configured with
`-DCMAKE_CROSSCOMPILING_EMULATOR=/absolute/path/to/qemu-aarch64` in a fresh build.
CTest's executable tests then use that adapter. Host Python process harnesses are
omitted by FlashVM cross configuration; emulator presence does not make them run.
Without an execution adapter, treat the build as **build-only** and do not run
CTest expecting it to launch foreign binaries. `validate_platform.py` intentionally
rejects cross directories; it is the native platform acceptance runner.

## Run AVM2 and background GC under QEMU

| Linux ABI | `FVM_ZIG_TARGET` | Emulator |
| --- | --- | --- |
| x86 | `x86-linux-musl` | `qemu-i386` |
| x86-64 | `x86_64-linux-musl` | `qemu-x86_64` |
| ARMv7 hard-float | `arm-linux-musleabihf` | `qemu-arm` |
| ARM64 | `aarch64-linux-musl` | `qemu-aarch64` |
| RV32 | `riscv32-linux-musl` | `qemu-riscv32` |
| RV64 | `riscv64-linux-musl` | `qemu-riscv64` |

For example, configure an RV32 build with a working Zig and QEMU installation.
Use a distinct build directory and the corresponding emulator for each target.

```sh
fvm_component="$PWD"
mkdir -p build-avm2-rv32
(
  cd build-avm2-rv32
  cmake "$fvm_component" \
    -DCMAKE_TOOLCHAIN_FILE="$fvm_component/cmake/toolchains/zig-linux.cmake" \
    -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=riscv32-linux-musl \
    -DFVM_DEFS_FILE="$fvm_component/cmake/profiles/minimal-jit.defs" \
    -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_TESTS=ON \
    -DCMAKE_CROSSCOMPILING_EMULATOR=/usr/bin/qemu-riscv32
)
cmake --build build-avm2-rv32 -- flashvm_tests_avm2_abc flashvm_tests_avm2_scalar \
  flashvm_tests_avm2_document_class flashvm_tests_avm2_background_gc \
  flashvm_tests_avm2_movie_domains flashvm_tests_avm2_script_traits \
  flashvm_tests_avm2_linked_symbols flashvm_tests_avm2_loader flashvm_tests_avm2_inheritance \
  flashvm_tests_avm2_interfaces flashvm_tests_avm2_exceptions flashvm_tests_avm2_statics \
  flashvm_tests_avm2_closures flashvm_tests_avm2_async flashvm_tests_avm2_worker_values \
  flashvm_tests_local_ref_cells
(cd build-avm2-rv32 && ctest -V -R '^flashvm_tests_(avm2_|local_ref_cells$)')
```

### SWF 9 playback suite for v0.2208

Use the `minimal-jit.defs` build above on each emulated Linux/musl target.
Configure with `-DFVM_SWF9_FIXTURES=/absolute/path/to/fixtures` after building
the Flex fixtures from source. Add the test targets below to the targets in
the preceding command. On native x86-64, use the same test selection in the
AGG/JIT build with StyxRPC. [Source fixture commands](SWF9_COMPLETION.md#source-built-playback-corpus)

```sh
cmake --build build-avm2-rv32 --target flashvm_tests_avm2_button \
  flashvm_tests_swf_import_assets flashvm_tests_avm2_loader_stream \
  flashvm_tests_avm2_timeline
ctest --test-dir build-avm2-rv32 --output-on-failure -R \
  '^(flashvm_tests_(avm2_(abc|scalar|document_class|background_gc|movie_domains|script_traits|linked_symbols|loader|inheritance|interfaces|exceptions|statics|closures|async|worker_values|button)|local_ref_cells|swf_import_assets)|flashvm_swf9_(LoaderStream|SharedLoaderDomain)_(true|false))$'
```

The LoaderStream and SharedLoaderDomain entries pass the movie paths to the
test executables. The shared-domain movie decodes both embedded SWFs in AS3.
CTest gives each variant of that movie 120 seconds.
[Loader stream test](../tests/avm2_loader_stream.cpp) · [Shared-domain trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)

All six configurations completed the suite, with interpreter playback and
execution of emitted JIT code confirmed on each target.

| Linux ABI | Execution | JIT backend | CTest |
| --- | --- | --- | ---: |
| x86 | QEMU 7.2.0 | `x86` | 22/22 |
| x86-64 | Native | `x86-64` | 22/22 |
| ARMv7 hard-float | QEMU 7.2.0 | `armv7-a32` | 22/22 |
| ARM64 | QEMU 7.2.0 | `arm64` | 22/22 |
| RV32 | QEMU 7.2.0 | `riscv32` | 22/22 |
| RV64 | QEMU 7.2.0 | `riscv64` | 22/22 |

### Hosted StyxRPC on 32-bit Linux

Select `x86-linux-musl`, `arm-linux-musleabihf` or `riscv32-linux-musl`
and the matching QEMU user-mode runner. Set `FVM_ENABLE_STYXRPC=ON` and use
a profile with [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11), such as `minimal-jit.defs` or the media profile.
FlashVM can build Styx, UniBus and StyxRPC from workspace sources. A
detached FlashVM build uses an installed SDK for the same target ABI.
Supply `FVM_SWF9_FIXTURES` for the URLStream movie, as in the playback suite.

```sh
cmake --build "$profile" --target flashvm_tests_styxrpc_avm2_movies \
  flashvm_tests_styxrpc_avm2_url_stream flashvm_tests_styxrpc_named_slots \
  flashvm_tests_styxrpc_node_files flashvm_tests_styxrpc_variable_ref \
  flashvm_tests_avm2_async flashvm_tests_avm2_worker_values \
  flashvm_tests_styxrpc_host flashvm_styx_player
ctest --test-dir "$profile" --output-on-failure -R \
  '^(flashvm_tests_styxrpc_(avm2_movies|avm2_url_stream|named_slots|node_files|variable_ref)|flashvm_tests_avm2_(async|worker_values))$'
```

For paired tests configure the native C SDK with native DisVM and pass
executable QEMU wrappers through `STYXRPC_FLASHVM_TEST_HOST` and
`STYXRPC_FLASHVM_PLAYER`. Each wrapper runs the corresponding guest
binary and forwards all arguments. For example, the RV32 player wrapper
can execute the following command.

```sh
exec /usr/bin/qemu-riscv32 /absolute/rv32-build/flashvm_styx_player "$@"
```

Use the native Build fixture `Cells.swf` for `STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE`.
This verifies the wire connection from the 32-bit FlashVM guest to the
native DisVM and C SDK processes.
[Paired fixture and configuration](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) · [Port results](SWF9_COMPLETION.md#v02302)

### Earlier cross-port coverage

In v0.2067 these tests passed with Zig 0.15.2 and QEMU 10.0.13 on the five
foreign guest ABIs, and on native Linux x86-64. The FlashVM test executables
ran through the interpreter and entered emitted AVM2 code. The collector test
observed background tracing and a completed batch in root and nested AVM2
movies while a script retained objects in its stack, locals and domain slots.
The linked-symbol test checks instance fields, including a reference to a
child removed from the display list before a collection.
The Loader test exercises bound event methods, relative VFS paths, cancellation,
unload and recovery with a memory reader and explicit collection between ticks.
The inheritance test exercises cross-ABC classes, base constructors, virtual
dispatch, accessors and typed references to ordinary objects and clips.
In v0.2086 the closure and background GC tests passed again on these six ABIs.
The closure test observed eight native entries in JIT mode and a completed
background collection while the activation survived only through a function value.
[Closure test](../tests/avm2_closures.cpp)
In v0.2087 the AS3 task test checked interpreter and native worker entries on
the same six ABIs. It covers copying a closure and Table, sharing a local
queue, returning a result or exception, cancellation and movie replacement.
[Task test](../tests/avm2_async.cpp)
In v0.2088 the worker value test passed on all six ABIs. It checks a
cyclic graph with shared objects and a local queue, and retains the
restored result across GC. The headless cross builds use local resources.
The live-reference cases also ran on native Linux x86-64 with StyxRPC.
[Worker value test](../tests/avm2_worker_values.cpp)
In v0.2089 all six ABIs passed the standalone cell tests. The AVM2
fixture creates Object and Array literals, updates a computed index
in a worker, publishes the graph through a local Ref and checks mutex
release after execution. It verifies an actual native worker entry in JIT mode.
[Worker value test](../tests/avm2_worker_values.cpp) · [Local cells](../tests/local_ref_cells.cpp)
The [document fixtures](../tests/fixtures/avm2/README.md) describe their SWF
inputs. These are headless tests of the current ABC profile.

In v0.2090, `flashvm_tests_avm2_scalar` checked 86 expected trace values
and rejected six invalid programs. The test confirmed actual machine-code
entry without fallback on native Linux x86-64 and on each of the five
guest ABIs with Zig 0.15.2 and QEMU 10.0.13.
[Scalar SWF 9 test](../tests/avm2_scalar.cpp)

In v0.2095 the interface fixture with one and six `DoABC` blocks passed on
all six Linux ABIs in the interpreter and emitted code. The worker test
also checks `is Ref` and `as Ref` across a native local queue in the
headless profile.
[Interface test](../tests/avm2_interfaces.cpp) · [Worker test](../tests/avm2_worker_values.cpp)

In v0.2096 both Flex exception fixtures reached 63 native entries each,
with 32 method calls in interpretation and no JIT fallback, on all six Linux
ABIs. The verifier rejected ten invalid programs. A worker closure captured
a typed catch slot and preserved the identity of a `Ref` on all six ABIs.
[Exception test](../tests/avm2_exceptions.cpp) · [Worker test](../tests/avm2_worker_values.cpp)

In v0.2097, the static member ABC test and both locally generated Flex SWFs
passed on all six Linux ABIs. The tests check native entries without
fallback, typed class slots, bound methods and separated movie state.
The Flex filenames come from the source build script.
[Static member test sources](../tests/fixtures/avm2/README.md#build-static-member-tests)

In v0.2099, both generated SWF 9 variants exercised dynamic properties,
computed keys, deletion, membership and typed errors on all six Linux ABIs.
Each variant reached 15 native entries without fallback. A separate ABC test
rejects insufficient operand depth. [Dynamic property fixtures](../tests/fixtures/avm2/README.md#build-dynamic-property-tests)

## Evidence and remaining work

v0.762 validation: complete Release minimal core plus the four listed executables
built and linked for all three triples. ELF checks confirmed all twelve executable
CPU identifiers, load segments and absence of `PT_INTERP`. The ARM64 SDL player
also linked statically with target-built SDL 2.30.0 and bundled AGG.
That checkpoint recorded build coverage for ARM64 and RV64.
The detached toolchain fixture passed for all three triples, including compiler/
target-change rejection, paths with spaces and five invalid-input cases.
On this x86-64 Linux host the x86-64/musl binaries actually passed the stream
segment and MovieClip playback-info fixtures, the stream tutorial's exact PCM/
error cases (including the independent FFmpeg oracle), and generated SWF reference
runner cases. This is alternate-libc native execution, not foreign-CPU execution.
This restricted build host used an uncommitted validation-only launcher for Zig
executable self-location; the distributed toolchain calls ordinary Zig directly
and does not install or require that launcher.
Generated logs, installed SDKs and tool caches are outside the source repository.

See [current stage status](ROADMAP_STATUS.md). Linux native device/window checks,
reference Flash compatibility, other operating systems and SDL player execution
on the foreign targets remain separate acceptance gates.

`--artifact PATH` can be repeated to check already-linked FlashVM executables
against the same target ELF rules after the detached fixture succeeds.

Windows x64 explicit Zig/static-SDL build instructions (v0.770): [EN](CROSS_WINDOWS_ZIG.md) / [RU](CROSS_WINDOWS_ZIG.ru.md). Build/link evidence remains separate from Windows execution and device acceptance. Кросс-сборка не заменяет запуск на Windows.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
