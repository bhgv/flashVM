# SWF 10–24 progress

[Русский](SWF13_3D_PROGRESS.ru.md) · [Roadmap R01–R25](SWF13_3D_ROADMAP.md)

## 0.2499 — R04: checked AVM2 domain memory

SWF 10 admits the ten ABC domain-memory instructions `li8/li16/li32/lf32/lf64`
and `si8/si16/si32/sf32/sf64`, with verified operand counts and the existing shared
interpreter/JIT C entry-point dispatch. [Activation memory operations](../src/avm2/domain_memory_ops.cpp)
coerce operands before resolving the current buffer, then check the full range
before touching it. Integer loads of 8/16 bits are unsigned; 32-bit loads are
signed. Floating access uses IEEE binary32/binary64. All instructions are
little-endian regardless of the ByteArray.endian property, and never move its cursor.

[Domain binding](../src/avm2/domain_memory.cpp) provides ApplicationDomain.domainMemory
and MIN_DOMAIN_MEMORY_LENGTH (1024) for SWF 10. A domain has a zero-filled private
scratch buffer until an explicit ByteArray is assigned; null unbinds that
ByteArray. The selected buffer is strongly rooted by the domain and holds weak
subscriptions in the reverse direction, so a detached domain is collectible.
Length changes and zlib replacements are checked before committing them.
A shared ApplicationDomain shares its buffer within the same owning context.
Worker cross-context ByteArray sharing and atomic memory operations are not
implemented by this change.

[Domain-memory test](../tests/avm2_domain_memory.cpp) covers FWS and CWS,
all ten instructions, range/type failures, signedness and IEEE special values,
independent and explicitly shared domains, GC and weak subscriptions.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
Bundled dependencies run [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) subsequently passed the desktop Linux, Windows and macOS builds/startup and Android ARM64 compilation. This is build/startup evidence, not execution of the worker test on all four targets.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
<!-- source-links:end -->
 -V
```

[Native CI run 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
verified the expanded fixture on Linux x86-64 and ARM64 before publication:
23 exact trace values, FWS/CWS, 20 admission failures, 7 runtime faults per
mode, domain isolation, GC and weak subscriptions. It verifies native JIT
entry counts and zero interpreter fallback. The selected SWF/AVM2/codecs/
worker/channel/mutex regression suite on each architecture: **398 passed,
16 skipped, zero failed out of 414**. Reproduce the same regression selection
with the CTest expression below after building its matching executables.

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

The same runtime/test source blobs were checked on the temporary verification
branch; its CI-only workflow is not part of this master commit. Windows,
macOS and Android runtime tests of the new feature are not yet verified.
R04 remains open for Vector, generic types, Dictionary and remaining AMF3
behavior. No full SWF 10 or later compatibility claim.

## 0.2498 — R01: worker cancellation portability

The preceding Bundled dependencies Windows build failed on the GCC-specific
`__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` calls in the C worker implementation.
The new [platform flag](../ports/stop_flag.h) preserves acquire/release
semantics on GCC/Clang, uses [MSVC interlocked intrinsics](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
on Microsoft targets, and does not acquire a second mutex when cancellation
is read under the channel mutex. The [private worker record](../src/capi/worker_state.h)
is separated from its [lifecycle implementation](../src/capi/worker_c.c).
No public ABI change; the interpreter and JIT share the existing cooperative
polling/cancellation mechanism.

[Worker channel test](../tests/worker_stop_channel.c): 16 repetitions of
send and recv in a waiting worker and before start (64 native threads).
Checks idempotent stop, actual cancellation exception, unchanged pending
queue size and cleanup of wait registrations. No channel close is used
to unblock the worker. The [worker cancellation reference](WORKER_CANCELLATION.md)
distinguishes the script wrapper from direct raw C blocking I/O.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release player-images, without StyxRPC: **397 passed,
16 skipped, zero failed out of 413** SWF/AVM2/codecs/worker/channel/mutex
tests, including the previous native JIT sign-extension test.
The Windows-specific branch still requires MSVC CI compilation and
execution; do not count Windows as verified yet.

## 0.2497 — R03/R04: rendering hints and AVM2 sign extension

SWF 10 FileAttributes now retains UseDirectBlit (0x40) and UseGPU (0x20)
as hints, per the [SWF v10 specification, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
The [document reader](../src/swf/document.hpp) still rejects reserved bits and
rejects these hints in older containers. The [C metadata query](../src/swf/movieclip_timeline.cpp)
returns the same flags for a rooted or detached clip after GC. No GPU backend
is selected or implied; the current software path remains available.

AVM2 recognizes the Player 10 sign-extension instructions `sxi1` (0x50),
`sxi8` (0x51), and `sxi16` (0x52), as described by the
[ActionScript memory reference](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
The [decoder](../src/avm2/instruction_decode.cpp) uses the declaring plan's
SWF version for admission; the verifier records a single input and signed
integer output. For now admission is restricted to the SWF 10+ profile;
exact player/catalogue version distinctions are not yet established.
The [scalar operation](../src/avm2/scalar.cpp) masks the low bits and
computes the signed value using defined unsigned arithmetic. Primitive and
authored-object coercion use the existing numeric path. Both execution
engines dispatch through the same C ABI [`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) in
[handlers.cpp](../src/avm2/handlers.cpp); JIT does not require separate
instruction implementations per processor.

The [fixture](../tests/avm2_swf10_scalar_hints.cpp) verifies 17 cases
including boundaries, discarded high bits and primitive conversion,
all four combinations of render hints, FWS and CWS, both modes and
root/detached execution after GC. 544 trace comparisons across 32 initializer
executions; native JIT runs must have no interpreter entry or fallback.
Nine invalid fixtures check old versions, reserved bits and underflow
with inspection and transactional root/detached imports.

Reproduce with the player-images build (same configuration as below):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, no StyxRPC: **354 passed, 16 skipped,
zero failed out of 370** SWF/AVM2/codec tests.
Previous v0.2496 Bundled dependencies CI: Ubuntu, macOS and Android arm64
builds succeeded, Windows MSVC failed on GCC-specific atomics in
`worker_c.c` (job 160264903849). That portability failure is outstanding.
The documentation checker still reports pre-existing stale links outside
this change; unrelated automatic updates were omitted.

R03/R04 remain in progress. This implements sign extension, not domainMemory
loads/stores, Vector or their compiler lowering. Rendering hints are not a
claim of GPU acceleration. Linux x86-64 native JIT verified locally;
other architecture and player-version oracle testing remains outstanding.

## 0.2496 — R01/R02: declaring ABC plan version and regression audit

The [plan container version](../src/avm2/initializer.hpp#L414) is set by the
[parser](../src/swf/parser.cpp#L117), transferred to its [domain](../src/avm2/domain_resource.cpp#L99)
and retained in [worker copies](../src/avm2/worker_plans.cpp#L327).
The domain rejects unknown versions. This is a prerequisite for future
versioned class/API checks; the Player 10.0/10.1 catalogues are not yet added.
The [mixed version test](../tests/avm2_container_versions.cpp) loads SWF 9
and 10 in either order, checks independent plans after GC, and verifies JIT
entry statistics. The [worker test](../tests/avm2_worker_values.cpp) checks
the declaring version of the active worker plan; six variants, two versions
and both engines (24 local transport runs), with native entry and no fallback.

Extended Linux x86-64 Release player-images build, without StyxRPC:
**353 passed, 16 skipped, zero failed out of 369** SWF/AVM2/codec programs.
The first run revealed the missing skip rule for desktop toolbar without
external SWF/font and a stale expectation of unsupported child streams
(reproduced against the v0.2494 library). The updated test verifies root-only
muting, actual child PCM delivery and rejection of malformed child PCM.
The toolbar without fixtures is skipped, not counted as passed.

After the R03 player-images configuration:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

For the broad run, first build all matching test targets (or the full project).
The 16 skips reflect missing external SWFs, tooling or host capabilities.
Full multi-project build, physical devices, other ABIs, API catalogues and
R03 remain open.

## 0.2495 — first part of R03: DefineBitsJPEG4

R01 and R02 remain in progress; R03 has started. The shared
[parser](../src/swf/parser.cpp) and [AVM2 tag profile](../src/swf/avm2_profile.cpp)
admit tag 90 for SWF 10; the [bitmap decoder](../src/swf/bitmap.cpp) validates
the eight-byte header, offset and one exact zlib alpha stream after JPEG.
Embedded PNG/GIF use their own alpha, without a separate alpha stream.
A nonzero JPEG DeblockParam returns unsupported: the deblocking filter is
not implemented. For PNG/GIF the field does not apply.
AVM1 admission and the other new tags are unchanged.

The [JPEG4 test](../tests/image_codecs_swf_jpeg4.cpp) checks all truncated
resource prefixes, versions, budgets, JPEG/PNG/GIF, textured shape alpha
pixels, FWS/CWS, transactional import and JIT native entries without
fallback. Linux x86-64 player-images: JPEG4, JPEG2/3 and PNG/GIF all passed
(3/3). Physical devices, other ABIs and nonzero JPEG deblocking are unverified.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — initial audit and version admission

Base: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Series | Status | Evidence / remaining work |
| --- | --- | --- |
| R01 | In progress | Initial Linux x86-64 Release player-jit build identified stale shape-reader test calls after the SWF version parameter was introduced. Pass the original SWF 8 version explicitly to preserve the reserved-bit tests. Full baseline and other ABIs/physical devices still need a clean run. |
| R02 | In progress | AVM2 SWF 10 accepts the existing checked ABC and tag profile without requiring a Shape4 winding flag; AVM1 admission remains unchanged. Future container versions are unsupported before decompression. Versioned Player 10.0/10.1 API catalogues, domain version gates and mixed-version libraries remain open. |
| R03–R25 | Open | See the roadmap. No full SWF 10, SWF 13, Stage3D or Player 13 compatibility claim. |

The [SWF parser](../src/swf/parser.cpp) now separates the AVM2 and AVM1
admission boundaries. An accepted file still requires the existing ABC
verification and tag admission: changing the header is not a feature test.
The [ABC playback test](../tests/avm2_abc.cpp) exercises both SWF 9 and 10
with FWS/CWS, a detached movie, reload, invalid ABC and an instruction budget.
The [scalar test](../tests/avm2_scalar.cpp) checks 86 trace values for each
version, malformed methods, rejection of future versions, and native-entry
statistics. It passed in both interpreter and real native JIT on Linux x86-64,
with zero JIT fallback. The [AVM1 timeline test](../tests/swf_movieclip_timeline.cpp)
preserves rejection of an ordinary SWF 10 AVM1 movie.

Reproduction from the repository root, with CMake and Ninja installed:

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

All five selected tests passed. All 30 modified ABC and shape-test
programs were also built and passed (31 unique programs with the AVM1 timeline).
The documentation checker found stale anchors from earlier changes; the
unrelated bulk refresh is deferred to a separate change. This headless build excludes image codecs,
media and fonts; it is not a physical device or GPU validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
<!-- source-links:end -->
