# SWF 9, AVM2 and AS3 toolchain completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Implementation history](AVM2_ROADMAP.md) · [v0.2259 baseline](#v02259) · [v0.2268 results](#v02268)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

## Remaining work in order

The checklist below defines the release work. The stage table captures
v0.2258. Recheck older gaps against the current code and corpus before
changing behavior. Player and compiler work can proceed in parallel once
the baseline is recorded. Toolchain acceptance depends on correct execution
of its ABC and correct resource linking.

### 1. Record the baseline and profiles

- [x] Build one corpus at both Flex optimization settings with the Player 9 `playerglobal.swc`. Keep the source revision, SDK and build configuration with each member matrix and CTest JUnit report.
- [x] Run the v0.2258 configurations and the additional Linux x86-64 combination of AGG, image codecs, fonts and StyxRPC. Check the 98 declarations from the font-disabled profile in the combined profile. Count getters and setters independently and distinguish missing and skipped checks in the report. [Results](#v02259)
- [x] Record SWF 9 tags, ABC instructions, Player 9 APIs and FlashVM extensions in a matrix with references, checks and profile limits. [Compatibility matrix](SWF9_MATRIX.md)

### 2. Complete AVM2 and ABC verification

- [x] Compare rules at branch joins and exception handlers, operand and scope stack types and depths, name resolution and script and class initialization order. Fix confirmed verifier and execution differences. [Verifier acceptance](#v02279)
- [x] Complete remaining call and construction forms, enumeration receivers, coercions and diagnostics when comparisons against Player 9 expose gaps. Exercise native and authored classes together, namespaces, inheritance, exceptions and effects across nested calls. [AVM2 call and construction acceptance](#v02284)
- [x] Run accepted and rejected ABC in interpreter and JIT, including exception paths, execution budgets, garbage collection and debugger stops. The engines agree on the results and effect order in this corpus. [v0.2263 evidence](SWF9_MATRIX.md#property-receivers-and-integer-operands)

### 3. Complete SWF 9 playback and Player 9 APIs

- [x] Check scenes, labels, navigation, frame and input order, object lifetime, masks and depths on independent SWFs. Compare AVM1, AVM2 and mixed loading, including cancellation, listener removal, unloading and domain release. Recheck the remaining `LoaderContext` behavior against current tests and reference behavior. [Timeline and loading acceptance](#v02285)
- [x] Implement layout of HTML images in `TextField`. Check width, alignment, wrapping, relayout after loading and text replacement. Verify pixels and line geometry alongside the existing image identity checks. [Layout and pixel checks](AVM2_TEXT_REFLECTION.md#image-positions-in-html-text)
- [x] Route IME composition through text input and focus. Verify updates, commit, cancellation and focus changes through the native API and the SDL2 event queue. [Composition input](FVM_INPUT_DISPATCH_COMPOSITION.md)
- [ ] Exercise the IME path with physical input and document the host profiles.
- [x] Close reference-confirmed gaps in display and assets, fonts and rich text, BitmapData, filters, audio and video, built-ins and E4X, ByteArray/AMF, timers, networking and storage. Check observable behavior and errors. A passing member test records the case it exercises. [Media and image checks](#v02286) · [Loader reuse](#v02287) · [Player 9 results](#v02258)

### 4. Complete FlashVM extensions in AVM2

- [x] Verify capture of lexical cells and typed instance fields in tasks, `Ref` target rebinding and deletion, nested live references and repeated access through the same lease. [Worker and Ref checks](#v02287)
- [x] Complete end-to-end scenarios for `Async`, `Channel`, `Mutex`, `Table`, UniBus, StyxRPC and remote task execution. Cover reference exchange, access refusal, cancellation, release and connection loss. [Extension acceptance](#v02288)
- [x] Compare the contract in DisVM and the standalone C SDK. Exercise applicable AVM1, AVM2 and Limbo/Dis directions and verify identity, permissions and lifetimes. [Extension acceptance](#v02288) · [Extensions and paired checks](AVM2_ROADMAP.md#5-flashvm-extension-parity)
- [x] Run a source `asinc` task from a native AS3 build against DisVM and the C SDK. Verify writes, cell identity and lease release through both Unix sockets and TCP. [Source asinc fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

### 5. Complete the AS3 frontend and ABC generator

- [x] Extend the Coco/R frontend from declaration trees to expressions and statements with source ranges. [Syntax tree](#v02289)
- [x] Connect name resolution, imports, namespaces, scopes and captures to a program model with source-located binding results. [Name binding](#v02290)
- [x] Verify type checking and coercions, classes and interfaces, inheritance, accessors, parameters, calls and external library signatures in the native project ABI. Exercise branches, loops, exceptions, closures and E4X in the native project and SWF 9 tests. [Primitive conversions](#v02291) · [Closure and native project checks](#v02292)
- [x] Emit verifiable ABC with correct stack and scope state, exception tables, metadata, `debugfile`/`debugline` and local names. Verify lowering of `asinc` and captures into a native task. Compare programs compiled by the native toolchain and Flex in both engines. [ABC metadata and native checks](#v02293) · [Frontend](../../compiler/as3/README.md) · [Toolchain and IDE](AVM2_ROADMAP.md#6-compiler-linker-and-dis-ide)

### 6. Complete project and resource linking

- [x] Verify linking of source modules, SWCs and authored assets. Check reference and signature resolution, reachable ABC selection and relocation of linked resources and symbols, including dynamic definition lookup. [Linker acceptance](#v02294)
- [x] Check FWS/CWS 9 with a document class, `DoABC`, `SymbolClass`, timelines and assets. Cover mixed source and SWC inheritance, identifier collisions, diagnostics for bad inputs and reproducible builds. The resulting SWFs play in both engines. [Linker acceptance](#v02294) · [SWL linker](../../linker/README.md) · [SWC reachability](../../linker/swl_link_swc_reachable.md)

### 7. Complete the Dis IDE workflow

- [x] Exercise Build, Run, Test and Debug from unsaved buffers and VFS through compilation to local and attached players. Check source-located compiler and linker errors, source view, breakpoints, stepping, stack, Watch and console. [Local IDE acceptance](#v02295) · [Attached source debugging](#v02296)
- [x] Check stops in a constructor, a linked module and a task, reads of frame locals and a repeat stop after Apply. Preserve breakpoints, open sources and Watch across the rebuild. [Apply and task acceptance](#v02297) · [Debugger](../../ide/DEBUGGER.md)

### 8. Run release acceptance

- [x] Run independent SWF 9 movies with AVM1, AVM2 and mixed loading, SWF 1–8 regressions and native AS3 toolchain projects. Compare traces, frames, errors, task shutdown and debugging. Record corpus provenance and reproduction commands. [Release corpus](#v02298)
- [x] Run the 22-test AVM2 playback suite on native x86-64 and QEMU x86, ARMv7, ARM64, RV32 and RV64. Record interpreter and JIT execution on each. [Port results](#v02299)
- [x] Run graphics, media and the hosted StyxRPC bridge on all six Linux ABIs. [64-bit results](#v02300) · [32-bit StyxRPC results](#v02302)
- [ ] Record physical display, input, audio and capture acceptance. [Remaining device checks](#v02302)
- [x] Repeat startup, first-frame, advance, debugging and garbage collection measurements using the recorded method. Publish observed coverage and limits. Release requires reproducible evidence for claimed features, an independent corpus and AS3 projects built, run and debugged with the native toolchain. [Measurements](#v02301) · [Acceptance and performance](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance)

## Stages at v0.2258

| Stage | Work | Completion check | v0.2258 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every supported entry links to evidence or names an explicit coverage gap. | All 2,179 declarations link to passing checks in the font-enabled profile. |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | Both engines agree on frame, event and input order. | Recorded cases cover timeline transitions, event clones, and input policies. |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Linked resources preserve identities and pixels. Loader returns and releases the correct domain. | The corpus checks LoaderInfo provenance, locked bitmap pixels and decoded FLV tracks. |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Player 9 behavior and diagnostics are covered by source or ABC regression tests. | The corpus checks the LocalConnection client and domain policy, XMLSocket framing and NetConnection remoting. |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | Ordinary graphs keep aliases and live cells keep lease identity across local and paired transports. | The standalone SDK verifies paired transfers. Loader and URLStream verify their negotiated VFS reads. |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | Build and Debug produce working SWF 9, with diagnostics and stop locations tied to source. | Build and Debug exercise typed getRect(null) in both engines. |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | The target matrix and reproducible performance results are recorded per build. | [Player 9 acceptance and coverage](#v02258) |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Source-built playback corpus

The corpus uses both Flex optimization settings and compares checked-in traces
for timeline reentry, Player 9 APIs, E4X and shared application domains. The
input, scene and Loader tests also compare display state, event order and
byte counters. A JIT build runs each movie in the interpreter and JIT. The
image-codec profile adds the fragmented PNG, GIF and JPEG cases.

Set `FLEX_HOME` to the Flex SDK and `PLAYERGLOBAL_HOME` to the directory
containing `9.0/playerglobal.swc`. From the repository root, build the SWFs
once and point each CMake profile at the same fixture directory.

```sh
fixtures="$PWD/build/swf9-fixtures"
sh flashVM/tests/fixtures/avm2/build-graphics.sh "$fixtures"
sh flashVM/tests/fixtures/avm2/build-loader-bytes.sh "$fixtures"
cmake -S flashVM -B build/swf9-corpus -DFVM_BUILD_TESTS=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_SWF9_FIXTURES="$fixtures"
cmake --build build/swf9-corpus --target flashvm_swf9_corpus
ctest --test-dir build/swf9-corpus -L '^swf9-corpus$' --output-on-failure
```

For cross builds, set `CMAKE_CROSSCOMPILING_EMULATOR` to a runner for the
target and keep the fixture directory readable from the target process.
Missing movies fail the corresponding cases. CTest lists each trace and Flex
variant independently. Use the same command with `player-images.defs` for
the codec path or `-DFVM_ENABLE_STYXRPC=OFF` for a build without the bridge.
[Registered cases](../cmake/tests/Swf9Corpus.cmake) ·
[Fixture sources and individual checks](../tests/fixtures/avm2/README.md)

### Enable fonts and StyxRPC in the same profile

Use the same fixtures, SDK and reference inputs as in the other profiles.
The image profile disables fonts by default. Write a generated copy with
fonts enabled and select the StyxRPC bridge explicitly. Keep the generated
profile in the build directory.

```sh
profile="$PWD/build/swf9-fonts-styx"
mkdir -p "$profile"
sed 's/^NO_FONTS$/FONTS/' flashVM/cmake/profiles/player-images.defs > "$profile/combined.defs"
cmake -S flashVM -B "$profile" -DFVM_BUILD_TESTS=ON \
  -DFVM_DEFS_FILE="$profile/combined.defs" -DFVM_ENABLE_STYXRPC=ON \
  -DFVM_SWF9_FIXTURES="$fixtures" -DFVM_BUILD_REFERENCE_RUNNER=ON \
  -DFVM_SWF9_PLAYERGLOBAL="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc"
cmake --build "$profile" --target flashvm_swf9_corpus flashvm_swf9_catalogue
```

Use the same optional reference fixture paths in each configuration.
Run the CTest and coverage summary commands below with this `profile`.

On a native build, use the same Flex SDK and Player 9 SWC to check the
entire definition catalogue. The test verifies that every definition can be
resolved by name. It also compares computed static reads with scalar values
extracted from the SWC. The member TSV lists the cases associated with each
declaration, including a separate case column for the SDK values.
[Catalogue checker](../scripts/check_swf9_definitions.py)

```sh
cmake -S flashVM -B build/swf9-corpus -DFVM_BUILD_REFERENCE_RUNNER=ON \
  -DFVM_SWF9_PLAYERGLOBAL="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc"
cmake --build build/swf9-corpus --target flashvm_swf9_catalogue
ctest --test-dir build/swf9-corpus -R '^flashvm_swf9_player9_catalogue$' --output-on-failure
```

To count the declarations exercised by a particular build, pass its
member TSV and CTest JUnit report to the [member summary](../scripts/summarize_swf9_members.py).
Corpus entries with two Flex variants require both results. A failed
linked test takes precedence over a pass. The summary distinguishes
skipped cases, cases absent from the run, and declarations without a case.
Use `--annotated` to write the observed result beside each declaration.
Build the [external timeline cases](#timeline-benchmark-and-external-corpus)
and the [source references](#reference-sources-rebuilt-as-swf-9) when those
fixtures are available.

```sh
profile="$PWD/build/swf9-corpus"
ctest --test-dir "$profile" -L '^swf9-(corpus|reference)$' \
  --output-on-failure --output-junit "$profile/swf9-results.xml"
python3 flashVM/scripts/summarize_swf9_members.py \
  --matrix "$profile/player9-members.tsv" --junit "$profile/swf9-results.xml" \
  --annotated "$profile/player9-observed.tsv"
```

### Rebuild one fixture and audit coverage changes

Append each changed movie's base name to the fixture build command.
The script compiles both Flex variants and updates the authored derivatives
of each selected movie. A full rebuild compiles every listed source twice.

```sh
sh flashVM/tests/fixtures/avm2/build-graphics.sh "$fixtures" Player9SceneMembers
ctest --test-dir "$profile" -R '^flashvm_swf9_Player9SceneMembers_(false|true)$' --output-on-failure
```

Keep the previous annotated TSV as `player9-baseline.tsv` and compare
against a fresh full run of the same profile. The summary reports gained
and lost passes and exits with status 1 when a previously passed declaration
has lost its evidence. The `--unmapped` output lists only declarations
without linked cases, starting with the definitions that have the most gaps.
The full annotated TSV retains the exact case and outcome for every declaration.
[Fixture builder](../tests/fixtures/avm2/build-graphics.sh) ·
[Evidence summary](../scripts/summarize_swf9_members.py)

```sh
python3 flashVM/scripts/summarize_swf9_members.py \
  --matrix "$profile/player9-members.tsv" --junit "$profile/swf9-results.xml" \
  --baseline "$profile/player9-baseline.tsv" --annotated "$profile/player9-observed.tsv" \
  --unmapped "$profile/player9-unmapped.tsv"
```

## Native Build and Debug acceptance

The test uses the DisVM runtime built with the compiler service and its
`as3-project.dis` companion. From the repository root, build the runtime
and point the FlashVM test build at it.

```sh
./build-workspace.sh --projects disvm-runtime --no-install --no-player
cmake -S flashVM -B build/as3-playback \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_DISVM_AS3_RUNTIME="$PWD/build/workspace/disvm-runtime/disvm"
cmake --build build/as3-playback --target flashvm_avm2_native_project_checks
ctest --test-dir build/as3-playback --output-on-failure -R '^flashvm_avm2_native_project_'
```

In each DisVM engine, the worker exports Build and Debug from the same
source snapshots. FlashVM loads those exports in both engines and checks
the trace, authored and script-created display state, labeled timelines
and source steps into linked code. The optional native check requires
Python 3 and a built [compiler service](../../ide/COMPILER-SERVICE.md#build-and-package).
[Playback harness](../../disVM/runtime/test_as3_project_playback.py)

## v0.2302

Hosted StyxRPC builds on Linux x86, ARMv7 hard-float and RV32 with the
double-float ABI. The port uses the original Inferno POSIX lib9 source
list and server dispatcher. The ARM header matches the pinned source
byte for byte. The port adds C-compatible floating-point controls and a
kernel time64 futex adapter. FlashVM retains strict C89/C++98 at the
bridge. An explicit native shutdown now observes release of the broker's
carrier reference before it returns. On RV32 the descriptor-free 9P
carrier test passed 40 consecutive runs after this change.
[Inferno source manifest](../../lib/styx/SOURCES.jsonl) · [SDK portability](../../lib/styx/docs/porting.md) · [Shutdown implementation](../../lib/styx/client/mux_loop.c)

| Linux ABI | Standalone Styx | Standalone hosted StyxRPC | Combined media and FlashVM bridge | FlashVM and DisVM pairs |
| --- | ---: | ---: | ---: | ---: |
| x86 | 12/12 | 26/26 | 27/27 | 47/47 |
| ARMv7 hard-float | 12/12 | 26/26 | 27/27 | 47/47 |
| RV32 | 12/12 | 26/26 | 27/27 | 47/47 |

The 32-bit tests use Zig 0.15.2 and QEMU 10.0.13. The hosted StyxRPC
SDK tests consume the installed target-built Styx and UniBus packages.
The combined profile enables AGG, fonts, image codecs, FFmpeg and StyxRPC.
Its 27 cases include the earlier 20 software media checks, five bridge
checks and two worker checks. Paired tests run the guest FlashVM in the
interpreter and JIT against native x86-64 DisVM and C SDK processes over
Unix sockets and TCP. They cover source `asinc`, AVM2 interfaces and
class cells, VFS positions and live reference exchange in both directions.
[Bridge build and commands](CROSS_LINUX_ZIG.md#hosted-styxrpc-on-32-bit-linux) · [Media fixtures and profile](#reproduce-the-media-profiles)

On Linux x86-64 the standalone Styx and StyxRPC suites passed 22/22 and
27/27 respectively, and the complete native SDK integration run passed
305/305. Physical display, keyboard, IME, speaker, microphone
and camera acceptance remains open. SDL2 dummy and simulated capture
results are recorded in the software matrix.
[Device checks and software baseline](#v02300)

## v0.2301

Three native Linux x86-64 runs used GCC 14.2 and the AGG, fonts, image
codecs and StyxRPC profile with the default CMake build type. Each sample
per engine uses 200 new movie contexts and first frames, 1,400 advances
and explicit collections, and 100 debug runs. The debug test checks three
source stops, the selected engine, the return value and the final trace
and exception on every run. The ordinary conditional test and four CTest
regressions for shared Loader domains and native projects passed.

Ranges are means per operation across the three samples, in process CPU
microseconds. Startup covers context creation and setup in a running VM.
The debug sample measures loading and first-frame execution with local
source callbacks. UI latency and remote debugger transport require their
own measurements.

| Engine | Context startup | Load and first frame | Advance | Collect | Debug first frame with three stops |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interpreter | 35.68–40.80 | 982.67–1,145.18 | 70.14–83.96 | 63.26–76.24 | 471.40–577.00 |
| JIT | 36.31–43.27 | 1,093.78–1,355.75 | 79.63–97.47 | 62.24–77.05 | 498.63–531.70 |

Use the [font and StyxRPC profile](#enable-fonts-and-styxrpc-in-the-same-profile)
and the Flex and Player 9 SDK paths from the source corpus. Fresh Timeline
builds differ from the earlier inputs only in the Flex `ProductInfo` tag.

```sh
sh flashVM/tests/fixtures/avm2/build-graphics.sh "$fixtures" Timeline
(
  cd flashVM/tests/fixtures/avm2
  "$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
    -compiler.debug=true -compiler.compress=false -compiler.omit-trace-statements=false \
    -static-link-runtime-shared-libraries=true -output="$fixtures/DebugMovie.swf" demo/DebugMovie.as
)
cmake --build "$profile" --target flashvm_tests_avm2_timeline flashvm_tests_avm2_source_debug
for sample in 1 2 3; do
  "$profile/flashvm_tests_avm2_timeline" --benchmark "$fixtures"/Timeline-*.swf
  "$profile/flashvm_tests_avm2_source_debug" --benchmark-conditions "$fixtures/DebugMovie.swf"
done
```

## v0.2300

FFmpeg reads and seeks use the C++98 limits of the SDK timestamp type.
The WAV/PPM test checks the first timestamp, seeking past the supported
range, seeking back to zero and the decoded samples and pixels. The
Styx Loader test detects linker wrapping support at configuration time.
The native linker runs the extra `Ropen` iounit cases. Zig 0.15.2 runs
the session, stream and Loader cases supported by its linker.
[FFmpeg test](../tests/multimedia_ffmpeg.c) · [Styx test selection](../cmake/StyxRpc.cmake)

All software media rows use AGG, fonts, image codecs and the source-built
FFmpeg 6.1.6 SDK. The five QEMU 10.0.13 guests use Zig 0.15.2, Linux/musl
and FFmpeg's portable C build (`--disable-asm`). The SWF checks compare
both VM engines, including full H.263, VP6 and VP6A reference frames,
buffered and progressive Loader reads, HTML image layout, text snapshots,
sound and stream tracks. `Player9Devices` supplies simulated camera and
microphone data. The four SDL2 checks use dummy video and audio devices.
The separate x86-64 SDK run passed all 305 tests, including the native
FlashVM–DisVM pairs and the source `asinc` cases.
[Source movies](#source-built-playback-corpus) · [Video and Loader references](#reproduce-the-video-frame-checks) · [SDK integration setup](../../lib/styxrpc/README.md#build)

| Linux ABI | Execution | Graphics and media | Hosted StyxRPC | SDL2 dummy |
| --- | --- | ---: | ---: | ---: |
| x86 | QEMU | 20/20 | — | — |
| x86-64 | Native | 20/20 | 5/5 | 4/4 |
| ARMv7 hard-float | QEMU | 20/20 | — | — |
| ARM64 | QEMU | 20/20 | 5/5 | — |
| RV32 | QEMU | 20/20 | — | — |
| RV64 | QEMU | 20/20 | 5/5 | — |

The hosted Styx SDK supplied Linux64 builds in v0.2300. The portable Styx
codec and StyxRPC scalar, managed, record, hybrid and scheduler checks
passed 6/6 each on x86, ARMv7 and RV32. The hosted results on those three
ABIs are recorded in v0.2302. Physical device checks remain open.
[32-bit results](#v02302) · [SDL composition](FVM_INPUT_DISPATCH_COMPOSITION.md)

### Reproduce the media profiles

Generate the profile by changing [`NO_FONTS`](../cmake/BuildDefinitions.cmake#L15) to [`FONTS`](../cmake/BuildDefinitions.cmake#L15) and [`NO_MEDIA`](../cmake/BuildDefinitions.cmake#L14)
to [`MEDIA`](../cmake/BuildDefinitions.cmake#L14) in `player-images.defs`. Supply Flex movies through
`FVM_SWF9_FIXTURES` and the rebuilt media and Loader references through
`FVM_SWF9_MEDIA_REFERENCE_FIXTURES` and `FVM_SWF9_SOURCE_REFERENCE_FIXTURES`.
Use the Zig guide for the five cross targets and set
`FVM_FFMPEG_CONFIGURE_FLAGS=--disable-asm`. The original v0.2300 runs
enabled `FVM_ENABLE_STYXRPC` on Linux64. Enable it on 32-bit targets as
well to reproduce the combined v0.2302 profile.
[Zig configuration](CROSS_LINUX_ZIG.md) · [Reference fixture build](#reproduce-the-video-frame-checks)

```sh
cmake --build "$profile" --target flashvm_tests_multimedia_ffmpeg \
  flashvm_test_avm2_pixels flashvm_test_swf9_loader_reference \
  flashvm_test_avm2_player9_tracks flashvm_test_avm2_player9_audio flashvm_test_avm2_player9_sources
ctest --test-dir "$profile" --output-on-failure --output-junit "$profile/media.xml" -R \
  '^(flashvm_tests_multimedia_ffmpeg$|flashvm_swf9_(reference_video_colorconversion_|reference_loader_(reuse|bitmap_transparency)_|Player9(StreamTracks|Audio|Devices|MarkupImages|SnapshotColor)_|MarkupLayout_))'
```

With StyxRPC enabled also build the five `flashvm_tests_styxrpc_` test targets
registered in `cmake/StyxRpc.cmake` and run CTest with that prefix. For
native SDL2 use `FVM_BUILD_DESKTOP_FRONTEND`, `FVM_ENABLE_SDL_AUDIO` and
`FVM_SDL_AUDIO_DEVICE_TESTS` and build `flashvm_test_avm2_text_composition`,
`flashvm_tests_sdl_audio_queue` and `flashvm_tests_sdl_audio_quantum`.
Run the `flashvm_swf9_SDLTextComposition_` pair and the `flashvm_sdl_queue_dummy`
and `flashvm_sdl_quantum_dummy` tests with `SDL_VIDEODRIVER=dummy` and
`SDL_AUDIODRIVER=dummy`.

For the 32-bit SDK checks build the Styx and StyxRPC components with
`STYX_HOSTED=OFF` and `STYXRPC_HOSTED=OFF` respectively. Use the same
toolchain and emulator, with a matching `Unibus::wire` build for StyxRPC.
Run `styx-portable-codec` and the `styxrpc-scalar`, `styxrpc-managed`,
`styxrpc-portable-records`, `styxrpc-portable-hybrid` and
`styxrpc-channel-scheduler` CTest cases.

## v0.2299

The 22-test AVM2 playback suite passed on native x86-64 with AGG, Fonts,
image codecs and StyxRPC, and under QEMU 10.0.13 on x86, ARMv7 hard-float,
ARM64, RV32 and RV64. The five cross builds use Zig 0.15.2 and
`minimal-jit.defs` without StyxRPC. Each row exercises interpretation and
emitted code. `flashvm_tests_avm2_source_debug --conditions DebugMovie.swf`
also checks three conditional source stops and the result in each engine
on all six targets.
[Playback build and command](CROSS_LINUX_ZIG.md#swf-9-playback-suite-for-v02208) · [Debug fixture](../tests/fixtures/avm2/README.md#memory-loader-and-source-debugging)

The memory Loader checks now distinguish a live parent's relative nested
load from replacement inside `COMPLETE`, which cancels the pending child
read. The unchanged root-replacement case checks retirement of old work.
The three invalid static const writes require a pending `ReferenceError`
with `errorID` 1074, matching the runtime behavior recorded for v0.2284.
[Loader fixtures](../tests/fixtures/avm2/README.md#build-loader-fixtures) · [Const write behavior](#v02284)

## v0.2298

The three x86-64 profiles passed 865 SWF 9 corpus and reference cases
(295 with fonts and StyxRPC, 295 with fonts, 275 with StyxRPC and without
fonts) and 18 focused ABC checks. The font profiles passed all 2,179
Player 9 declarations. The others passed 2,081, with 98 tied to tests that
were not run in that profile. Both native AS3 project checks passed in
the DisVM interpreter and JIT, each loading the generated films in both
FlashVM engines. The mixed-movie checks exercised AVM1 roots, AVM2 child
domains and VFS loading.
[Corpus and report commands](#source-built-playback-corpus) · [Native project commands](#native-build-and-debug-acceptance)

The reference runner advances generated two-frame FWS versions 1, 2 and
3 with background changes. The legacy runner and native regressions
passed for SWF 4–8. The 10 external AVM1 traces match the original films
and expected outputs at [Ruffle revision 02ba23c](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm1).
Run `undefined_to_string_swf6`, `swf6_string_as_bool`, `equals_swf5`
and `biturshift_swf8` directly. Pass `--timeline 1` for the six
`equals2_swf{5,6,7}` and `lessthan2_swf{5,6,7}` films, then compare the
entire trace to the corresponding `output.txt`.
[Legacy runner](SWF_REFERENCE_RUNNER.md) · [Generated timeline fixtures](../scripts/test_reference_runner.py)

## v0.2297

The local AS3 debugger rebuilds the exact applied source snapshot through
the typed IDE source channel. Both engines preserve the original stop after
a failed rebuild. On success, the breakpoint follows the retained return
statement to its new line. The source tabs and Watch pin survive, and
continuing prints the revised value. A separate ABC line point stops
the spawned task on its own source line with its local `sample` equal to 17.
The task then resumes and retires. The Stage and MovieClip debugger
regressions for AS2 also passed in both engines with SDL2 dummy video.
[Paired Apply and task regression](../../ide/tests/check_as3_desktop.py)

## v0.2296

The attached player accepts the native AS3 `.sources` companion, supplies
the exact compiled text through its paired source catalog and applies line
breakpoints by their project paths. The two-process test compiles a native
project, attaches the IDE debugger, reads the linked file from its published
byte range and stops in the document constructor. A source step into the
linked call exposes both frames and the argument value. The interpreter passed
over Unix and the JIT passed over TCP.
[Attached AS3 test](../../ide/tests/check_as3_attached.py)

## v0.2295

The paired desktop synchronizes pending AS3 dependency buffers before Test,
Compile and Debug. On x86-64 with SDL2 dummy video and raster workers, both
DisVM modes ran an unopened VFS import and then ran a revised buffer without
writing its file. Build marked a compiler error on line 3 of that dependency
and a rejected SWL header on line 1 of the matching scene plan. Debug stepped
into the linked function with the exact editor revision in the source view.
The AS2 shelf test also passed with and without SWD in both engines.
[Paired AS3 desktop test](../../ide/tests/check_as3_desktop.py)

## v0.2294

The seven SWL tests passed. The selection regression now covers reflection
in a library block reached by a fixed reference from the entry. Fresh Flex
archives supplied the code library, combined artwork, binary base chain
and static cell interface to both native build modes. Both built and played
FWS and CWS 9 with mixed inheritance, relocated assets and labeled frames.
The tests also check source diagnostics, lazy definition lookup and
stepping into linked source.
[Linker regression](../../linker/tests/swc_reachable.c) · [SWC build and playback](../../ide/dis/examples/as3-inheritance/README.md)

The inheritance builds produced 24 byte-identical SWFs across DisVM
engines. With the same source paths, the separate library project also
produced identical release and debug films, labeled film, cell film and
debug source index. The test repeats the SWC build in the same workspace
and compares its exports. Debug embeds the source path, so moving the
workspace changes the debug bytes.
[Project reproducibility test](../../disVM/runtime/test_as3_project.py)

## v0.2293

The native compiler writes ABC metadata and trait indices for class,
interface, member and package function annotations. The six annotated
traits in the fixture match Flex in both optimization settings, including
the order of multiple annotations, their counted strings and per-field
attachments. Four native Build and Debug films and both Flex films passed
in the interpreter and JIT. All 94 FIR tests and both native playback
checks passed, including exception flow, debug stops, frame locals and
source `asinc` tasks.
[ABC encoder](../../fir/v1/compiler/abc_metadata.inc) · [Metadata and playback checks](../../disVM/runtime/test_as3_metadata.py)

## v0.2292

The native project compiler emits synchronous function expressions in
class methods. Sibling and nested closures share mutable cells after the
owning method returns, and a named function keeps its recursive binding
within its own body. FlashVM also removes an inherited repeated lexical
class when the Flex capture depth requires it. It keeps dynamic scope
entries and distinct class identities. The same closure trace passed in
both Flex optimization settings and four native Build and Debug films,
each in the interpreter and JIT.
[Closure fixture](../tests/fixtures/avm2/demo/Player9ClosureMovie.as) · [Native fixture](../tests/fixtures/avm2/project/asinc/DefaultsDocument.as3)

The three Linux profiles passed 295, 295 and 275 SWF 9 tests and six
focused AVM2 checks each. The 94 FIR tests and the two native project
playback checks passed. The project checks exercise type and signature
diagnostics, including a typed closure with a missing return path.
The optional SWC project build passed in both DisVM modes.
[Native Build and Debug](#native-build-and-debug-acceptance) · [Closure capture](../src/avm2/bound_method.cpp)

## v0.2291

The native project compiler accepts `uint`, `Number`, `Boolean` and `String`
calls with one argument. Both integer conversion forms also work when the
result is discarded. The checks cover wrapping to unsigned 32 bits,
`String(null)`, named local callable shadowing, evaluation of discarded
operands and arity diagnostics. The same source produced
the expected trace in four native Build and Debug films and two Flex films
with Player 9 settings. Both FlashVM engines passed all six. The 94 FIR tests,
two DisVM project checks and two native project playback checks also passed.
[Native primitive conversions](../../fir/v1/doc/fir1_abc.md) · [Project playback](../../disVM/runtime/test_as3_project_playback.py)

## v0.2290

The Coco/R program model resolves lexical definitions, named and wildcard
imports, source namespace aliases and `use namespace`. It marks captures in
nested functions and tasks and records unresolved, ambiguous and runtime
lookups. The binding test covers package imports with trivia, Unicode
identifiers, hoisted `var` and `const` bindings, catch variables and `with`.
A Player 9 film built with Flex confirmed block-wide namespace selection
and function scope for a nested `const` in both engines. All 12 frontend
tests passed, including a run with address and undefined behavior checks.
The same instrumented build checked binding record indices in 322
program models from the source corpus used in v0.2289.
[Program model](../../compiler/as3/frontend/as3_bind_program.md) · [Binding test](../../compiler/as3/frontend/tests/binding.c)

## v0.2289

Coco/R now collects a syntax tree with statement, declaration, operator and
operand ranges. The native C99 test checks source links, associativity,
constructor calls, ASI, UTF-8 byte ranges, E4X interpolations, array elisions
and recovery after reaching the tree limit. All 11 frontend tests passed
in the detached build, including the declaration-only API. Syntax acceptance
and diagnostics matched the prior parser on 330 source fixtures in the AS3
examples, AVM2 corpus and StyxRPC tests. The 322 accepted sources also
produced trees with valid links, ranges and operator arities. Name binding
and the native ABC backend remain separate acceptance items.
[Syntax API](../../compiler/as3/frontend/as3_collect_syntax.md) · [Test](../../compiler/as3/frontend/tests/syntax_tree.c)

## v0.2288

Ten native tests passed for AVM2 tasks, worker results, channels, cells,
mutexes and tables. The mutex test creates the wrapper through the public
`Mutex` constructor and still checks that `mutex.list()` returns that same
object with origin `this`.
[Mutex regression](../tests/mutex_shared.c) · [Remote transfer](../tests/function_remote_graph.cpp)

The standalone C SDK profile passed 256 tests, including Unix and TCP
cell leases, table permissions, cancellation, disconnect and UniBus.
Enabling the FlashVM bridge host added 42 checks in the two FlashVM/DisVM
directions and seven remote-launch, library and VFS checks. All passed.
Remote launch ran over Unix and TCP in both engines.
[Bridge configuration](../../lib/styxrpc/examples/README.md) · [Paired tests](../../lib/styxrpc/cmake/DisvmTests.cmake)

## v0.2287

Reusing a Loader for a new URL clears the former child and byte counters
during the call. `LoaderInfo` retains its class identity. The independent
`loader_reuse` trace checks two consecutive loads with buffered and streamed
VFS reads. The SWFs use v9 headers and preserve the original ABC and the
child's encoded byte count. The three Linux profiles passed 293, 293 and 273
SWF 9 tests and six focused AVM2 checks each. [Loader metadata](AVM2_SWF_LOADER.md#intrinsic-content-metadata)

Both Flex variants passed `LexicalRef`, `WorkerDomains`, `WorkerReturnedPlans`
and `WorkerLifetime`. They check lexical and typed captures, deleting and
recreating a referenced property, multiple paths to one lease, and another
worker transfer of the returned graph.
[Lexical capture](../tests/fixtures/avm2/demo/LexicalRefMovie.as) · [Nested worker graph](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)

## v0.2286

The original SWF 9 image reference verifies opacity for JPEG and RGB PNG
and transparency for RGBA PNG, with buffered reads and progressive streams.
The three Linux profiles passed 291, 291 and 271 SWF 9 tests and six focused
AVM2 checks each. The combined FFmpeg, AGG, fonts, image codecs and StyxRPC
profile passed nine checks, including independent H.263, VP6 and
VP6A frames and Player 9 audio and stream tracks.
[Image reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/loader_bitmap_transparency) · [Video references](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/visual/video/colorconversion)

## v0.2285

When a script constructs a display subclass, it uses the nearest available
linked symbol in the same SWF dictionary. Authored `TextField` children keep
their placement names and populate typed fields before the constructor runs.
The three independent films check inherited children and five ticks each of
`nextScene` and `prevScene` in both engines. The three Linux profiles passed
289, 289 and 269 SWF 9 tests and six focused AVM2 checks each.
[Timeline implementation](../src/avm2/scene.cpp) · [Registered references](../cmake/tests/Swf9Reference.cmake)

The corpus also exercises mixed AVM1 and AVM2 loading, buffered and stream
loading, cancellation, reuse and domain teardown. `loadBytes` uses the
context's application domain. URL `load` accepts `checkPolicyFile = false`
and `securityDomain = null` in this profile. Native and SDL2 queue composition
passed in both Flex variants using SDL's dummy driver. Physical IME input
remains an acceptance item for a host with a display and input devices.
[Loader context](AVM2_SWF_LOADER.md) · [Composition input](FVM_INPUT_DISPATCH_COMPOSITION.md)

## v0.2284

The AVM2 checks cover class construction, numeric Array indices, repeated
class captures, enumeration, typed returns and base calls. The Player 9
Flex film for file-local members and the raw ABC film for shadowed base
fields pass in interpreter and JIT. The three Linux profiles passed 286,
286 and 267 SWF 9 tests and six focused AVM2 checks each.
[Call and construction evidence](SWF9_MATRIX.md#call-and-construction-checks)

## v0.2283

Eight independent films cover enumeration, typed returns and `instanceof`.
The three Linux profiles passed 284, 284 and 265 SWF 9 tests and six focused
AVM2 checks each. [Enumeration and return references](SWF9_MATRIX.md#enumeration-and-return-references)

## v0.2282

Two independent films exercise class objects built by repeated `newclass`.
The traces include static, instance, bound and `callstatic` calls and calls to
different runtime bases. Both films keep the original ABC and use a v9 SWF
header. The three Linux profiles passed 276, 276 and 257 SWF 9 tests and
six focused AVM2 checks each. [Class captures and calls](SWF9_MATRIX.md#call-and-construction-checks)

## v0.2281

`constructsuper_null` checks both missing receiver values inside a
constructor that uses an already initialized native base.
`constructprop_dynamic_primitive` checks a function and nonconstructible
values found through `Number.prototype`.
The three Linux profiles passed 274, 274 and 255 SWF 9 tests and six
focused AVM2 checks each. The two references match in the interpreter and JIT.
[Constructor references](SWF9_MATRIX.md#call-and-construction-checks)

## v0.2280

The independent `class_init_interpreter_mode`, `supercalls_coerce`,
`construct_interface` and `constructprop_method` films exercise Array
indexing, invalid super receivers and constructor diagnostics.
[Call and construction tests](SWF9_MATRIX.md#call-and-construction-checks)

Three x86-64 profiles passed 272, 272 and 253 SWF 9 tests. Each profile
passed six focused AVM2 checks. The Array test exercised a read and a write
using a nonpublic namespace set.

## v0.2279

The `scope_optimizations` reference now resolves the instance field before
coercion and the script class name after coercion. Direct native instances of
`Object`, `Shape`, `Sprite` and `MovieClip` are already initialized when their
ABC constructor begins. Constructors with authored bases retain their
base-initialization check.
[Outer scope reference](SWF9_MATRIX.md#outer-scope-indices)

The verifier acceptance covers accepted and rejected operand and scope
joins, protected ranges, typed catch cells, outer-scope indices and
closure captures. The script trait, inheritance and movie-domain tests
check eager and lazy initialization, including a cycle between scripts.
The three x86-64 profiles passed 268, 268 and 249 SWF 9 tests and six focused
AVM2 checks each.

## v0.2278

The original `with` bytecode now runs in both engines with the same direct
and captured property lookups. A write incompatible with the catch slot's
declared type now raises `TypeError` 1034. The slot path uses the same
exception for incompatible script and class field assignments.
[Outer scope reference](SWF9_MATRIX.md#outer-scope-indices) · [Typed catch regression](../tests/avm2_exceptions.cpp)

Three x86-64 profiles passed 267, 267 and 248 SWF 9 tests and six focused
AVM2 checks each.

## v0.2277

The depth and type verifiers propagate catch entries only from protected
instructions that can throw. The runtime uses the same instruction predicate.
Known joins of non-integer and integer operands require conversion before
an integer-only opcode. Scalar conversion instructions now carry the correct
absence of an authored class index in verification.
[Exception and branch joins](SWF9_MATRIX.md#exception-reachability)

The three x86-64 profiles passed 779 SWF 9 tests and 18 focused AVM2 checks.

## v0.2276

The independent `getouterscope` film now traces one global followed by the
display class chain in both engines. Class method ABC addresses logical
outer indices while Flex closures use their recorded capture layout.
Implicit string conversion reports the global and builtin class names.
[Outer scope indices](SWF9_MATRIX.md#outer-scope-indices)

Three x86-64 profiles passed 266, 266 and 247 SWF 9 tests. Each profile also
passed the ABC, exception, closure, domain, inheritance and script trait tests.

## v0.2275

ABC with a zero-depth operand stack now loads when the protected range is
unreachable. A reachable catch entry still requires one operand slot.
[Exception reachability](SWF9_MATRIX.md#exception-reachability)

The reference playback suite adds both orders of `scopes_dont_cache`, superclass
calls, interface dispatch and type checks, and constructor order during timeline
placement. The fixtures use SWF 9 containers with the original decompressed
bodies and byte-identical trace files. The playback runner checks the
interpreter and native JIT in each case.
[Pinned fixtures](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2) · [Reference builder](../tests/fixtures/avm2/build-source-reference.sh)

The three x86-64 profiles passed 265, 265 and 246 SWF 9 tests. Each profile
passed five additional tests for ABC, exceptions, script traits, inheritance
and movie domains. Both font-enabled profiles covered 2,179 declarations.
The profile without fonts covered 2,081. Its test selection omitted the
checks for 97 text members and `FocusEvent.toString`.
Both native project runs, both SDL2 composition tests with the dummy driver
and all four source `asinc` checks over Unix sockets and TCP passed.

## v0.2274

Depth verification now joins an exception handler from reachable instructions
in its protected range. The regression returns before that range. The
independent `verify_unreachable_exception` fixture now emits both expected
lines in the interpreter and JIT. The source reference builder keeps the
original decompressed body and places it in a SWF 9 container when the
fixture is present. [Exception reachability](SWF9_MATRIX.md#exception-reachability)

The three x86-64 profiles passed 259, 259 and 240 SWF 9 checks. Both native
project runs, both SDL composition tests and the four paired source `asinc`
tests also passed.

Ten unmodified AVM1 probes from SWF 5 through SWF 8 matched the pinned Ruffle
trace files byte for byte. The cases cover Boolean and string coercion,
equality, ordered comparison and unsigned shift. The AVM1 unit run passed
134 tests and skipped interprocess LocalConnection after the host rejected
the Linux abstract Unix socket. [External AVM1 reference runner](SWF_REFERENCE_RUNNER.md#v0106--root-timeline-comparison) · [Pinned movies](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm1)

## v0.2273

The native AS3 project compiler accepts `int(value)` in expressions and
emits the AVM2 integer conversion instruction. Build and Debug exercise
negative fractions, numeric strings, wrapping at 32 bits, `null` and
booleans. The over-arity and missing-argument cases report the call site.
The paired source `asinc` fixture converts the live cell value inside its
task. Native builds in both DisVM modes and the four Unix socket and TCP
checks passed. [Expression grammar](../../fir/v1/compiler/source-grammar/scalar.atg) · [Native playback checks](../../disVM/runtime/test_as3_project_playback.py)

FIR passed 94 tests, the AS3 syntax frontend passed 10, SWL passed seven,
and the selected DisVM integration suite passed 12.
Both native project checks and both inheritance runs confirmed the SWC
resources, source maps and debugger stops in FlashVM's interpreter and JIT.

## v0.2272

The native AS3 workflow produced the same `Cells.swf` in the two DisVM modes.
The film exposes an `int` local through `ref`, accepts a DisVM write, updates
the cell from a source `asinc` task and returns its live lease. DisVM verifies
identity by writing through the returned lease and reading through the first
one. It also checks the returned lease after closing the first one. Four tests
cover the interpreter and JIT over Unix sockets and TCP. All 256 standalone
StyxRPC tests passed. [Paired fixture and commands](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

Every row passed the 22-test SWF 9 playback suite in the interpreter and JIT.
The emulated ports use Zig 0.15.2, QEMU 10.0.13 and `minimal-jit.defs` without
StyxRPC. The native run uses AGG, fonts, image codecs and StyxRPC.
[Playback suite command](CROSS_LINUX_ZIG.md#swf-9-playback-suite-for-v02208)

| Linux ABI | Execution | CTest |
| --- | --- | ---: |
| x86 | QEMU | 22/22 |
| x86-64 | Native | 22/22 |
| ARMv7 hard-float | QEMU | 22/22 |
| ARM64 | QEMU | 22/22 |
| RV32 | QEMU | 22/22 |
| RV64 | QEMU | 22/22 |

Three native x86-64 samples used 200 openings and 1,400 ticks per engine.
Opening with the first frame, advancing and collection took 984–1,123,
72–82 and 64–71 CPU microseconds in the interpreter and 1,127–1,259,
83–97 and 66–71 in the JIT. [Timeline benchmark command](#timeline-benchmark-and-external-corpus)

## v0.2271

The SDL2 player routes updates and confirmed candidates to the focused native
editor. The Player 9 fixture checks the reading on `System.ime`, a cancelable
`textInput` and a `change` after editing. A stale focus or a cancelled
composition leaves the new focus eligible for ordinary input. The tests
exercise the native API and SDL's dummy video driver in both VM modes.
[Composition input](FVM_INPUT_DISPATCH_COMPOSITION.md)

The Linux x86-64 profiles passed 258, 258 and 239 SWF 9 tests. Two SDL
composition tests and four existing SDL input tests also passed. The x86
port passed all 22 selected checks under QEMU, including AVM2 JIT execution.

## v0.2270

`TextField` places embedded and externally loaded HTML images inside multiline
word-wrapped fields. The corpus checks two Flex optimization variants in the
interpreter and JIT. The cases compare image pixels, the field clip, line
geometry before and after the external SWF loads, and removal on plain-text
assignment. [HTML images](AVM2_TEXT_REFLECTION.md#image-positions-in-html-text)

The three headless Linux x86-64 profiles passed 256, 256 and 239 SWF 9 tests.
The two profiles with fonts include the new pixel checks.

## v0.2268

The ABC verifier checks the string names in `newobject`. The native compiler
emits a string conversion for numeric literal keys. Both return instructions
apply the method's declared result type in the interpreter and JIT.
[ABC checks](SWF9_MATRIX.md#object-literal-names) · [Return checks](SWF9_MATRIX.md#typed-returns)

`TextField` now retains the text position of an HTML image with a `src`
attribute. The tests cover whitespace, the marker's text format, named image
identity, loading from VFS and replacement with the same plain text.
[Image positions and remaining layout work](AVM2_TEXT_REFLECTION.md#image-positions-in-html-text)

Native AS3 accepts inherited reads of `DisplayObject.loaderInfo`. The project
test checks the LoaderInfo's link to the document root and the original movie
frame rate after the Stage rate changes. The expanded SWC runs exercised
authored assets, binary superclass and interface chains, source discovery
and source debugger stops in the two DisVM modes and both FlashVM engines.
`Cells.swf` and `InheritedCells.swf` passed paired live-cell playback over
Unix sockets and TCP in both modes.
[Inheritance and SWC test procedure](../../ide/dis/examples/as3-inheritance/README.md)

Linux x86-64 passed 747 SWF 9 tests across three headless profiles, 252
standalone StyxRPC tests, 94 FIR tests, 10 AS3 frontend tests and seven SWL
tests. The native Build and Debug playback cases passed in both DisVM modes.

Three x86-64 runs with fonts and StyxRPC used 200 opens and 1,400 advances
per engine per sample. In CPU microseconds, load and first frame, advance
and collect took 1,118–1,219, 83–90 and 77–79 in the interpreter and
1,285–1,571, 95–115 and 78–89 in JIT.
[Timeline benchmark](#timeline-benchmark-and-external-corpus)

## v0.2265

`Loader.loadBytes` now applies only the application domain from `LoaderContext`.
The focused fixture checks the URL policy flag and security domain independently.
The three Linux x86-64 headless corpora passed 254, 254 and 239 tests.
Both font-enabled profiles validated 2,179 declarations. The font-disabled
profile validated 2,081 and had 98 unrun declarations. Five additional FlashVM
checks covered the reference runner, AVM1 reference traces and StyxRPC loading.
[Loader contract and fixtures](AVM2_SWF_LOADER.md) · [Compatibility matrix](SWF9_MATRIX.md)

The standalone SDK passed all 252 tests using the tool paths from the workspace
CMake build. The suite exercised AVM1, AVM2 and Dis peers over Unix and TCP,
including live cells, cancellation and reconnection.
[Paired test setup](../../lib/styxrpc/examples/disvm/REF_PORT_CANCELLATION.md)

The Coco/R syntax and declaration suite passed 10 tests. SWL passed seven
tests, including ABC packaging, SWC block selection, scenes and source maps.
DisVM passed 12 compiler, VFS, export and debugger checks. Both native AS3
playback tests passed, including source `asinc` tasks in Build and Debug,
playback in both FlashVM engines and source stops in linked code.
[Frontend](../../compiler/as3/README.md) · [SWL](../../linker/README.md) · [Build and Debug](#native-build-and-debug-acceptance)

Three samples on Linux x86-64 with fonts and StyxRPC used 200 opens and
1,400 advances per engine per sample. Times are CPU microseconds per operation.
[Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 961–1,086 | 71–79 | 62–73 |
| JIT | 1,113–1,261 | 81–99 | 65–76 |

## v0.2260

The [compatibility matrix](SWF9_MATRIX.md) links the SWF profiles, wire
instructions, Player 9 declaration catalogue and FlashVM extensions.
The inventory matches 59 admitted root tag IDs and 149 ABC wire opcode IDs.

`pushscope` preserves non-null scope values, including primitives.
A null or undefined input raises TypeError 1009 or 1010. The ABC tests
check an ordinary scope read and uncaught and caught failures in the
interpreter and JIT. [Scope execution](../src/avm2/execute.cpp) ·
[Exception checks](../tests/avm2_exceptions.cpp)

The two dedicated ABC and exception tests pass in all three Linux x86-64
profiles below. The corpus and reference runs also pass in those profiles,
with 252, 237 and 252 tests in the same order as the table below.

## v0.2259

The Linux x86-64 baseline reuses the v0.2258 runtime, builds the corpus
with Flex 4.16.1 and the Player 9 SDK, and uses the pinned navigation
and rebuilt external fixtures. All three profiles have AGG, image codecs
and JIT enabled.

| Fonts | StyxRPC | Tests passed | Declarations passed | Linked tests not run for declarations |
| --- | --- | ---: | ---: | ---: |
| Enabled | Disabled | 252 | 2,179 | 0 |
| Disabled | Enabled | 237 | 2,081 | 98 |
| Enabled | Enabled | 252 | 2,179 | 0 |

The member TSVs and JUnit reports identify the 98 by declaration key.
They are 89 `TextField` members, six `Font` members, the `TextLineMetrics.height`
and `TextLineMetrics.descent` fields and `FocusEvent.toString`. The external
focus event check is registered when fonts are enabled. The check for
`TextSnapshot.setSelectColor` passes in all three profiles.
[Combined profile](#enable-fonts-and-styxrpc-in-the-same-profile) ·
[Reference test registration](../cmake/tests/Swf9Reference.cmake)

## v0.2258

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests unavailable in the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 252 | 2,179 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 237 | 2,081 | 98 |

Both Flex variants run in the interpreter and JIT. The corpus checks
per-movie script grants, the HTTPS downgrade rule, exact and legacy
SharedObject namespaces, and the 32-bit capability word supplied by the
host. Granting access to a loader's content leaves the byte-access
decision with the loader's existing policy.

`TextSnapshot.setSelectColor` paints the recorded glyph bounds in the
current scene position. The fixture checks color changes after garbage
collection and clearing selection. `TextField.getImageReference` returns
the same display object for a named embedded display class or the same
Loader for a URL in the current HTML. The URL test loads SWF content over
VFS and checks assignment of plain text invalidates both references.
HTML image layout, including width, alignment and wrapping, remains open.

The Linux Adobe Flash Player 9.0.124 debug projector returned 0 for
`Capabilities._internal`. It returned a stable `System.ime` object with
`Capabilities.hasIME` false. FlashVM's owner-local IME follows that
profile and supports EventDispatcher listeners. Operating-system input
composition remains unavailable.

[Security and image cases](../tests/reference/player9_movie_security.inc) ·
[Authored selection](SWF_AUTHORED_TEXT.md) ·
[Player 9 callback](FVM_PLAYER9_SET_CALLBACK.md)

The native Dis IDE Build and Debug checks pass in both engines. All 141
configured StyxRPC tests and 94 FIR tests pass. StyxRPC checks cover
class-cell transfers in both directions and Loader through VFS. QEMU
runs pass ten cases each on i386, ARMv7, ARM64, RV32 and RV64. They cover
movie security, primitive members, System commands, streamed Loader and
shared Loader domains with both Flex settings. Each native timeline
benchmark sample used 200 opens and 1,400 advances.
The observed x86-64 CPU microseconds per operation are below.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| Fonts | Interpreter | 491–625 | 24–29 | 14–18 |
| Fonts | JIT | 540–608 | 27–31 | 14–18 |
| StyxRPC | Interpreter | 471–565 | 22–26 | 14–16 |
| StyxRPC | JIT | 547–653 | 28–34 | 14–17 |

The broader acceptance plan still includes full AS3 compiler semantics,
IME composition from the operating system, HTML image layout and runs
on physical display, input and capture hardware.
[AVM2 roadmap](AVM2_ROADMAP.md) ·
[StyxRPC integration](../../lib/styxrpc/cmake/DisvmTests.cmake)

## v0.2257

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 246 | 2,171 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 233 | 2,074 | 97 |

Both Flex variants verify that four `System` methods and
`Security.showSettings` deliver the calling SWF's source to the native host.
The test submits a keyboard event, verifies the UTF-8 clipboard text and the
error outside native input, checks accepted and denied debugger commands,
and confirms the timer queue survives a pause. The SDL player enables the
clipboard for interactive windows. Embedded hosts supply their own debugger
decisions and settings UI. [Player 9 callback](FVM_PLAYER9_SET_CALLBACK.md)

`String.localeCompare` compares the first unequal UTF-16 units or the
lengths of matching prefixes. SWF 9 and 10 retain the special null and
undefined behavior. Both Flex variants check embedded zeros, surrogate
pairs and a detached method call.
[Fixture](../tests/fixtures/avm2/demo/Player9PrimitiveMembersMovie.as) ·
[Adobe's SWF 9 test](https://github.com/adobe/avmplus/blob/858d034a3bd3a54d9b70909386435cf4aec81d21/test/acceptance/as3/String/localeCompare_585791.as)

Native Build and Debug checks run through the DisVM compiler and both
FlashVM engines. StyxRPC checks exchange class cells over Unix and TCP.
The VFS case checks short writes, EOF and a fid that survives unmount.
The playback fixture verifies debugger attachment in the requested engine.
[StyxRPC integration](../../lib/styxrpc/cmake/DisvmTests.cmake) ·
[Loader VFS checks](../tests/styxrpc/avm2-movies.c)

The selected eight tests pass under QEMU 10.0.13 on i386, ARMv7, ARM64,
RV32 and RV64. They cover the two System fixtures, primitive members,
streamed Loader input and shared Loader domains, each with both Flex
optimization settings. On native x86-64 all 141 configured StyxRPC tests
and all 94 FIR tests pass. [Cross-build instructions](CROSS_LINUX_ZIG.md)

Three samples per engine and profile on x86-64 used 200 opens and
1,400 advances per sample. Values are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| With fonts | Interpreter | 452–473 | 20–22 | 12–14 |
| With fonts | JIT | 530–759 | 26–36 | 13–18 |
| With StyxRPC | Interpreter | 457–483 | 20–23 | 13–14 |
| With StyxRPC | JIT | 535–561 | 26–29 | 13–14 |

Eight declarations still lack linked tests. They are `Security.allowDomain`,
`Security.allowInsecureDomain`, the two `Security.exactSettings` accessors,
`Capabilities._internal`, `System.time`, `TextField.getImageReference`
and `TextSnapshot.setSelectColor`.

## v0.2256

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 244 | 2,165 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 231 | 2,068 | 97 |

Both engines check FlashRichText range export and replacement, authored
TextSnapshot glyph geometry and hit testing, the order and payload of E4X
mutation callbacks, Error placeholders and exception construction, and
XMLSocket policy endpoint registration by source. The font-enabled profile
gains nine declarations and the profile without fonts gains seven.
[Rich text](AVM2_TEXT_REFLECTION.md) · [Authored text](SWF_AUTHORED_TEXT.md) ·
[E4X](AVM2_XML.md) · [Error](AVM2_ERROR_STACK_TRACE.md) · [Socket policy](AVM2_SOCKET.md)

Fourteen declarations remain without a passing linked case. Eleven are
in `flash.system`. The others are `String.localeCompare`,
`TextField.getImageReference` and `TextSnapshot.setSelectColor`.

## v0.2255

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 244 | 2,156 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 231 | 2,061 | 95 |

Both engines check styled HTML, UTF-16 text runs, empty Function construction,
mouse and keyboard redraw requests, and the two directions of the authorized
ExternalInterface bridge. The host fixture exercises rejection of AVM1 from
ByteArray and from the Loader library reader. The IME checks cover preferences
and errors when a conversion provider is unavailable. The accessibility
methods raise Error #2014 in the profile without an accessibility provider.
[Text and fonts](AVM2_TEXT_REFLECTION.md) · [Loader](AVM2_SWF_LOADER.md) ·
[Host fixture](../tests/fixtures/avm2/demo/Player9HostPolicyMovie.as)

The font-enabled profile adds 36 passing declarations. The 23 unmapped
declarations include 12 in `flash.system`, six in `flash.text` and five
global declarations. The priority packages
`flash.net`, `flash.display` and `flash.media` still have passing tests for
every declaration.

## v0.2254

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 240 | 2,120 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 229 | 2,040 | 80 |

Two Flex variants exercise the camera cursor request and microphone echo
suppression on both VM engines. The host checks both cursor preferences and
the independent desktop pointer state. The PCM check sees a correlated
sample drop from 4096 to 1024, an independent signal at 2048 and full
4096 amplitude after disabling suppression. Adobe Projector 32.0.0.465
accepted both cursor settings with a synthetic V4L2 source.
[Camera](AVM1_CAMERA.md) · [Microphone](AVM1_MICROPHONE.md)

The corpus verifies 45 native constructor results and errors against
the Adobe Projector trace. Stylesheet cases verify replacement, clearing,
numeric and font conversion and errors. The font tests play a Loader
client and a separately built library, then verify registration survives
unload and the retained glyphs still render.
[Constructors](../tests/fixtures/avm2/demo/player9-constructors.txt) ·
[Styles and embedded fonts](AVM2_TEXT_REFLECTION.md)

The font-enabled profile adds 59 passing declarations. Every entry in
`flash.net`, `flash.display` and `flash.media` has a passing linked test.
Of the 59 declarations without such a test, 21 belong to `flash.text`
and 20 to `flash.system`. The desktop run passed 7 tests. Four cases
requiring a V4L2 device were skipped.

## v0.2253

Both native profiles added 21 passes.

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 236 | 2,061 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 227 | 1,987 | 74 |

A SWF 9 probe in Adobe Projector 32.0.0.465 returned Error #2014 for
the two profile-wide SharedObject operations and TypeError #2007 for
null. The local storage case verifies these diagnostics and checks the
persisted object is preserved. The same projector verified 17 global
constructor length constants and refusal of assignment. The new
source-built cases exercise dynamic member lookup in both Flex variants.

SoundMixer checks waveform order, stretch, endian selection, FFT bins and
the atomic refusal of protected output. A desktop fixture injects stereo
PCM into a SWF 9 timeline and verifies the samples accepted by SDL in the
interpreter and JIT.
[Storage](AVM1_SHARED_OBJECT.md#profile-wide-storage-calls) ·
[Spectrum](AVM1_SOUND.md#analyze-the-desktop-mix-from-as3) ·
[Class length trace](../tests/fixtures/avm2/demo/player9-class-lengths.txt)

The matrix has 118 declarations without linked tests. In the priority
packages, `flash.display` and `flash.net` have no unmapped declarations.
The remaining three `flash.media` rows are `Camera.setCursor`,
`Microphone.useEchoSuppression` and `Microphone.setUseEchoSuppression`.

## v0.2252

Both native profiles added six passes for remote SharedObject.

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent from the profile |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 232 | 2,040 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 223 | 1,966 | 74 |

Both Flex builds exercise Use, a rejected incomplete transaction, a
complete synchronization event, a manual AMF0 change and an automatic
AMF3 change. They check a client method from an RTMP type 16 message,
Release and continued use of the same application session. The desktop
loopback checks the packet bytes in the interpreter and JIT.
[SharedObject guide](AVM1_SHARED_OBJECT.md#synchronize-an-as3-object-over-rtmp) ·
[Runtime case](../tests/reference/avm2_player9_remote_shared.cpp) ·
[TCP loopback](../frontend/tests/rtmp_remote_shared.py)

The matrix has 139 declarations without linked tests. In the priority
packages, `flash.display` has 0, `flash.net` has 2
(`SharedObject.deleteAll` and `SharedObject.getDiskUsage`) and `flash.media`
has 5 (Camera cursor, two microphone echo suppression entries and two
SoundMixer analysis methods).

## v0.2251

Both native profiles added two passes for NetStream.checkPolicyFile.

| Linux x86-64 profile | SWF 9 tests passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 230 | 2,034 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 221 | 1,960 | 74 |

The source-built test exercises a successful read of the decoded FLV,
missing and admitted cross-domain policies, another calling domain and
retired frame provenance. Both Flex variants check that the setter takes
effect for the next play. The interpreter and JIT also run the desktop
HTTP transfer with a redirect to a separate origin.
[Video policy](AVM1_NET_STREAM.md#read-progressive-video-pixels-in-as3) ·
[Runtime test](../tests/reference/avm2_player9_video_policy.cpp) ·
[HTTP test](../frontend/tests/video_policy.py)

The matrix has 145 declarations without linked tests. The 13 open priority
rows cover eight SharedObject operations and five declarations for camera
cursor control, microphone echo suppression and audio analysis.

## v0.2250

The six Stage fullscreen declarations passed in both native profiles.

| Package | Unmapped in v0.2249 | Newly verified | Unmapped in v0.2250 |
| --- | ---: | ---: | ---: |
| `flash.display` | 6 | 6 | 0 |
| `flash.net` | 10 | 0 | 10 |
| `flash.media` | 5 | 0 | 5 |
| Whole matrix | 153 | 6 | 147 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 228 | 2,032 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 219 | 1,958 | 74 |

The Stage fixture checks monitor dimensions, copied source rectangles,
synthetic input refusal, a refused native request and confirmed entry
and exit. It also checks the event target and host-initiated exit.
Both Flex variants run in the interpreter and JIT on x86-64, x86,
ARMv7, AArch64, RV32 and RV64. The SDL dummy display checks the
intermediate texture dimensions and source transform, mouse mapping,
navigation keys and Escape.
[Stage and events](AVM2_SCENES_EVENTS.md#fullscreen) ·
[Fixture](../tests/fixtures/avm2/demo/Player9FullscreenMovie.as) ·
[SDL test](../frontend/tests/fullscreen.c)

The 15 open priority rows cover eight SharedObject operations, two
NetStream policy accessors, Camera cursor control, two Microphone echo
suppression entries and two SoundMixer analysis methods.

## v0.2249

Both native profiles added 34 passes and retained every previous pass.

| Package | Unmapped in v0.2248 | Newly verified | Unmapped in v0.2249 |
| --- | ---: | ---: | ---: |
| `flash.display` | 12 | 6 | 6 |
| `flash.accessibility` | 15 | 12 | 3 |
| `flash.net` | 10 | 0 | 10 |
| `flash.media` | 5 | 0 | 5 |
| Whole matrix | 187 | 34 | 153 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 226 | 2,026 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 217 | 1,952 | 74 |

`DisplayObject.scrollRect` keeps a private Rectangle copy. Its offset affects
content transforms and point hits. The raster compositor clips a subtree
through the projected rectangle, including rotating and nested viewports.
`opaqueBackground` paints the specified RGB within the display envelope.
The background alone does not count as a shape hit. Null clears either
setting. A scroll rectangle requires raster composition. Direct vector
path export and `BitmapData.draw` with ALPHA remain unavailable with
scroll rectangles.
[Pixel and hit test](../tests/fixtures/avm2/demo/Player9ViewportMovie.as)

`Number`, `int` and `uint` support `toFixed`, `toExponential` and
`toPrecision`. Formatting rounds the binary value to decimal digits and
checks the permitted precision. The Player 9 locale case methods share
ordinary String case conversion. Dynamic reads verify five constructor
length constants. Dis IDE Build and Debug call the numeric methods on
typed locals. The FIR verifier admits primitive method receivers for ABC.
[Primitive tests](../tests/fixtures/avm2/demo/Player9PrimitiveMembersMovie.as) ·
[Native compiler project](../tests/fixtures/avm2/project/DefaultsDocument.as3)

A loaded AVM1Movie reports `IllegalOperationError #2014` from `call` and
`addCallback` when interoperability is unavailable. The tests cover this
refusal. Calling between VMs remains open. Twelve methods of the base
`AccessibilityImplementation` match the SDK defaults, including errors
2143 and 2144 for role and state. Connecting those methods to operating
system accessibility remains separate.
[Service tests](../tests/fixtures/avm2/demo/Player9ServicesMovie.as)

The six remaining `flash.display` rows cover Stage full screen.
`flash.net` still has remote SharedObject, local storage accounting and
deletion, and video policy access. `flash.media` has camera cursor control,
microphone echo suppression and mixer analysis left.

## v0.2248

Both native profiles added 16 passes and retained every previous pass.

| Package | Unmapped in v0.2247 | Newly verified | Unmapped in v0.2248 |
| --- | ---: | ---: | ---: |
| `flash.net` | 11 | 1 | 10 |
| `flash.display` | 17 | 5 | 12 |
| `flash.media` | 15 | 10 | 5 |
| Whole matrix | 203 | 16 | 187 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 224 | 1,992 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 215 | 1,918 | 74 |

The [publication test](../tests/reference/avm2_player9_publish.cpp) inflates
ScreenVideo tiles and checks the Video surface. Each publication retains
its own reference. A queue rejection preserves the preceding picture.
`setKeyFrameInterval` selects 1–48 accepted frames per period, default 15.
`setQuality` selects bytes per second and RGB precision on a 0–100 scale.
The default is 16,384 bytes per second with automatic precision. A zero
byte rate removes pacing. Each accepted packet sets the next deadline
from its encoded size. `setLoopback(true)` previews the last accepted
picture when a matching reference of the same size exists.
[Encoder](../src/standard/connection/rtmp_screen_encoder.inc) ·
[Transport](FVM_AVM1_SET_RTMP_TRANSPORT.md)

With `play(name, -1)` and zero `bufferTime`, `NetStream.liveDelay` measures
the received media lead to the end of the last packet in seconds. The
test observes 2 seconds, then zero with buffering and after close.
Automatic live or recorded selection at start −2 leaves the type unknown
and reports zero.

[Microphone monitoring](AVM1_MICROPHONE.md) uses its own voice.
The [audio test](../tests/reference/avm2_player9_audio.cpp) changes
`Sprite.soundTransform` while a nested SimpleButton voice plays and
checks both output channels. [LoaderInfo.bytes](AVM2_SWF_LOADER.md)
returns independent copies. The root SWF exposes FWS and children
retain the original input, including CWS and images.

Both Flex variants of Player9Publication, Player9Audio and LoaderStream
passed under QEMU on x86, ARMv7, AArch64, RV32 and RV64. The three
packages have 27 remaining declarations without linked tests. These
include remote SharedObject, NetStream file policy, Stage full screen,
DisplayObject clipping and background, AVM1Movie calls, camera cursor,
echo suppression and mixer analysis.

## v0.2247

Both native profiles added 22 passes and retained every previous pass.

| Package | Unmapped in v0.2246 | Newly verified | Unmapped in v0.2247 |
| --- | ---: | ---: | ---: |
| `flash.net` | 17 | 6 | 11 |
| `flash.display` | 32 | 15 | 17 |
| `flash.media` | 16 | 1 | 15 |
| Whole matrix | 225 | 22 | 203 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 224 | 1,976 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 215 | 1,902 | 74 |

The Flash Player 9 SDK declares zero-argument constructors for all 19
option classes covered here. The corpus checks instance identity, class
and superclass names, prototype membership, argument count and strict
casts. Existing static values still feed the same display and network
operations. A local SharedObject defaults its callback client to itself,
retains a replacement for the active session and rejects null. The SOL
writeback fixture checks the client and the stored data in separate
playback contexts.
[Option classes](../src/avm2/display_options.cpp) ·
[Constructor movie](../tests/fixtures/avm2/demo/DisplayOptionsMovie.as) ·
[Storage movie](../tests/fixtures/avm2/demo/Player9SharedObjectMovie.as)

Sound.id3 reads the standard plain text fields in ID3v2.3/v2.4 and
the text and track fields of ID3v1. The owner publishes the typed
metadata and the id3 event before Sound completion. The native desktop
data service reports the canonical response location using
[`FVM_AVM1_DATA_FINAL_URL`](../include/flashvm/avm1_data.h#L18) before [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14).
An attempt to read metadata from an unverified or foreign response raises
SecurityError. Audio playback is tested in both cases. Text encodings
include Latin-1, UTF-8 and UTF-16. Compressed and unsynchronised
frames, ID3v1 genre indexes and cross-origin policy grants remain open.
[Data transport](../include/flashvm/avm1_data.h) ·
[ID3 reader](../src/avm2/library_sound_id3.cpp) ·
[MP3 fixture](../tests/reference/avm2_player9_audio.cpp)

The three priority packages still have 43 unmapped declarations,
including remote SharedObject, live NetStream and file policy,
Stage full screen, display clipping, capture controls and mixer spectra.

## v0.2246

Both native profiles added nine passes and retained every previous pass.

| Package | Unmapped in v0.2245 | Newly verified | Unmapped in v0.2246 |
| --- | ---: | ---: | ---: |
| `flash.net` | 19 | 2 | 17 |
| `flash.display` | 37 | 5 | 32 |
| `flash.media` | 18 | 2 | 16 |
| Whole matrix | 234 | 9 | 225 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 224 | 1,954 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 215 | 1,880 | 74 |

FileReference.upload and FileReference.download use the existing owner queue.
Upload requires a valid selection from the same host binding. Download passes
the proposed basename to the host. A Linux upload can specify its multipart
field. The explicit test owner validates the request and delivers selection,
open, progress and completion events. Transfers use the existing HTTP(S)
host policy. POST downloads, additional request data, response body delivery
and the Windows-only test upload are still open.
[AS3 transfer binding](../src/avm2/library_files.cpp) ·
[Linux transfer](../frontend/linux/file_transfer.c) ·
[FileReference test](../tests/avm2_player9_host.cpp)

A dragged Sprite picks the target under the pointer outside its own subtree
and retains the drop when the gesture ends. MovieClip and SimpleButton share
the menu press routing. The Stage size setters accept the typed assignment
and preserve the host viewport. The corpus drives native pointer input and
checks the target and release events.
[Drop target](../src/avm2/input_target.cpp) ·
[Menu routing](../src/avm2/input_events.cpp) ·
[Stage policy](../src/avm2/stage.cpp)

The global SoundMixer transform is copied on read and write and applied to
the PCM mix before final saturation. The audio fixture confirms that changing
the matrix silences the output while a voice's playback position advances.
Device playback requires acceptance on an audio-equipped desktop.
[SoundMixer binding](../src/avm2/library_mixer.cpp) ·
[PCM routing](../src/swf/sound_mixer_read.inc) ·
[Audio test](../tests/reference/avm2_player9_audio.cpp)

The remaining 65 declarations in these three packages include remote
SharedObject and NetStream policy, Stage full-screen handling and clipping,
Camera and Microphone controls, ID3 and SoundMixer spectrum access.

## v0.2245

Both native profiles added 40 passes and retained every previous pass.

| Package | Unmapped in v0.2244 | Newly verified | Unmapped in v0.2245 |
| --- | ---: | ---: | ---: |
| `flash.net` | 39 | 20 | 19 |
| `flash.display` | 47 | 10 | 37 |
| `flash.media` | 28 | 10 | 18 |
| Whole matrix | 274 | 40 | 234 |

| Linux x86-64 profile | SWF 9 CTest cases passed | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 224 | 1,945 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 215 | 1,871 | 74 |

NetConnection retains the AMF choice and encodes HTTP requests in that
format. The host compares exact AMF0 and AMF3 envelopes and returns
independently encoded values to the AS3 Responder. A local connection
reports direct transport and checks errors for closed transport queries.
The configured proxy preference and the route actually used are separate
properties. Proxy fallback also requires a transport that implements it.
[AMF envelope](../src/standard/connection/amf_packet.cpp) ·
[Remoting movie](../tests/fixtures/avm2/demo/Player9RemotingMovie.as) ·
[Wire verification](../tests/reference/avm2_player9_sources.cpp)

A mixed FLV verifies the audio descriptor, decoded frames, displayed
cadence and the local audio and video output switches. The host checks
the initial and updated NetStream sound matrix and the PCM stop request.
The video rate limit applies to presentation while decoding preserves
the history needed by interframes. SoundChannel peak measurements come
from each native mixed voice. Camera activity uses recent timed RGB
samples. Capture device and speaker acceptance requires physical equipment.
[FLV track verification](../tests/reference/avm2_player9_tracks.cpp) ·
[Native peaks](../src/swf/sound_mixer_read.inc) ·
[Camera motion](../src/standard/camera_motion.cpp)

LoaderInfo resolves authored definitions to their defining film and
reports the parent and child relationships from native source origins.
Explicit cross-domain grants for loaded content remain open. The
Stage reports when focus is hidden by the source sandbox. BitmapData
keeps its earlier picture visible during a lock, and the fixture checks
the real pixels before and after unlock. The AS3 Perlin test also
compares the offset result with the established bitmap oracle.
[LoaderInfo](../src/avm2/loader_info.cpp) ·
[Stage focus](../src/avm2/stage.cpp) ·
[Bitmap presentation](../src/standard/bitmap_presentation.cpp)

Thirteen selected tests passed on each of x86, ARMv7, AArch64, RV32 and
RV64 under QEMU. Seven additional native regressions passed, including
the Dis IDE Build and Debug checks. The StyxRPC suite covered all 252
cases, with the two interpreter diagnostics confirmed by a separate rerun.

## v0.2244

The font-enabled profile verifies 1,905 of 2,179 Player 9 declarations.
Both native profiles added 84 passes and retained every previous pass.

| Package | Unmapped in v0.2243 | Newly verified | Unmapped in v0.2244 |
| --- | ---: | ---: | ---: |
| `flash.net` | 69 | 30 | 39 |
| `flash.display` | 66 | 19 | 47 |
| `flash.media` | 63 | 35 | 28 |
| Whole matrix | 358 | 84 | 274 |

Two LocalConnection owners use HTTP and HTTPS source identities. The
fixtures check granted, denied and closed routes, the receiving client
and typed receipts. The XMLSocket peer checks counted UTF-8 output,
zero terminators, two incoming messages, authorization and local and
remote closes. The NetConnection fixture compares the complete AMF0
request and routes its independently encoded reply to the Responder.
[LocalConnection](../tests/fixtures/avm2/demo/Player9LocalMovie.as) ·
[XMLSocket peer](../tests/fixtures/avm2/run_socket_fixture.py) ·
[AMF0 request and display-origin fixture](../tests/reference/avm2_player9_sources.cpp)

Display queries walk painted descendants in stage coordinates and filter by
the executing movie's origin. The test reassigns one child's native source
and checks its omission. Other cases check accessibility objects,
Stage focus-outline policy, Scene construction, decoded URL parameters
and the event channel on LoaderInfo. Script dispatch on LoaderInfo itself
raises error 2118.
[Display fixture](../tests/fixtures/avm2/demo/Player9DisplayContractMovie.as) ·
[Point query](../src/avm2/input_target.cpp) ·
[LoaderInfo](../src/avm2/loader_info.cpp)

NetStream consumes a 99-byte prefix and then a complete 165-byte FLV.
The test verifies the metadata client, buffer accounting, seek, pause,
togglePause and resume. The RTMP host fixture checks a data message,
a decoded ScreenVideo tile, two PCM samples and the retired publication
ticket. Camera mode and cadence are exercised with owner-supplied frames.
Sound cancellation rejects a late response. Two MP3 voices advance in a
native mixer, and stopAll silences the remaining output.
[FLV playback](../tests/fixtures/avm2/demo/Player9StreamMovie.as) ·
[RTMP host](../tests/reference/avm2_player9_publish.cpp) ·
[Native audio fixture](../tests/reference/avm2_player9_audio.cpp)

| Linux x86-64 profile | SWF 9 CTest cases | Declarations passed | Linked tests absent |
| --- | ---: | ---: | ---: |
| AGG, image codecs, fonts, without StyxRPC | 220 | 1,905 | 0 |
| AGG, image codecs, StyxRPC, without fonts | 211 | 1,831 | 74 |

The new movies run in both Flex variants and both engines. The QEMU suite
passed 97 tests each on x86, ARMv7, AArch64, RV32 and RV64. It includes
the new display, audio, RTMP, LocalConnection and AMF0 cases that run
in these profiles. The StyxRPC suite passed 252 tests. Ten additional
native regression cases passed, including loading through Styx VFS and
Build and Debug in Dis IDE. The native AVM1 cross-process LocalConnection
check was skipped because this host did not support the abstract socket.
Physical display, input and capture device acceptance remains open.

## v0.2243

The font-enabled profile verifies 1,821 of 2,179 Player 9 declarations.
The 200 additional passes reduce the unlinked declarations from 558 to 358.
All previous passes were retained in both native profiles. On Linux x86-64
the full fixture build took 3 minutes 11 seconds and invoked Flex 186
times. Rebuilding `Playhead` and its labelled variants took 1.8 seconds
and invoked Flex twice. Removing the optimized value fixture
from the JUnit report made the coverage check report 44 lost passes.
[Selected rebuild and coverage comparison](#rebuild-one-fixture-and-audit-coverage-changes)

The catalogue links error constructors to the exact types in the checked
trace. The value fixture also reads numeric and Array constants at runtime.
The library tests compare event clones, updated record values and the
sampler's reported frames. The hosted chooser test verifies single and
multiple selections, six metadata fields and the rejection of a cancelled
request's late result. Keyboard lock states are read from two different
host snapshots.
[Value fixture](../tests/fixtures/avm2/demo/Player9ValueMembersMovie.as) ·
[Library fixture](../tests/fixtures/avm2/demo/Player9LibraryMovie.as) ·
[Owner-thread host tests](../tests/avm2_player9_host.cpp)

Display queries `getBounds(null)` and `getRect(null)` use the object's own
coordinate space. A local `NetConnection.connect(null)` exposes the AS3
URI string `"null"`. The URI is null before connecting and after closing.
The corpus also runs the palette mapping, XML and Sprite drag checks.
Build and Debug in both DisVM engines export the typed geometry query.
FlashVM interprets and JIT-compiles the exports and checks source stepping.
[Geometry fixture](../tests/fixtures/avm2/demo/Player9SceneMembersMovie.as) ·
[Connection lifecycle](../tests/fixtures/avm2/demo/Player9ServicesMovie.as) ·
[Build and Debug fixture](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3)

| Linux x86-64 Release profile | Passed SWF 9 tests | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| AGG, image codecs, fonts, StyxRPC disabled | 202 | 1,821 | 0 | 358 |
| AGG, image codecs, StyxRPC, fonts disabled | 193 | 1,747 | 74 | 358 |

Both profiles cover interpreter and JIT. Each Linux/musl `minimal-jit`
profile passed 85 tests under QEMU on x86, ARMv7, ARM64, RV32 and RV64.
All 252 standalone StyxRPC tests and six SDL dummy-driver tests passed.
The native Styx VFS tests also passed for Loader and URLStream.
[Cross-build configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu) ·
[Loader VFS test](../tests/styxrpc/avm2-movies.c) ·
[URLStream VFS test](../tests/styxrpc/avm2-url-stream.c)

Of the declarations without linked checks, 69 belong to `flash.net`, 66
to `flash.display`, 63 to `flash.media` and 44 to the global package.
The chooser uses a controlled native callback in the test. Device
acceptance on physical display, input and media hardware remains open.

## v0.2242

The font-enabled profile verifies 1,621 of 2,179 Player 9 declarations,
an increase of 79. The corpus now checks gradient fills and strokes,
curves, shapes and removal against expected pixels. It checks blend-mode
reads and writes, the current host viewport and the decoded fields of
`Capabilities.serverString`.
[Graphics pixel test](../tests/avm2_graphics.cpp) ·
[Capabilities fixture](../tests/fixtures/avm2/demo/Player9CapabilitiesMovie.as)

The local SharedObject test starts from an independently specified AMF3 SOL,
checks object and string references and restores a ByteArray. The two
storage tests exercise a rejected flush, a retry, owner shutdown, reopening
and removal. AS3 also reads an AMF0 file containing XMLDocument with the
AMF3 default selected. The optional host fixture validates the PrintJob
request and page arguments, TextRenderer settings and the calls to the
authoring host. ProductManager covers the unavailable updater state.
[Local SharedObject formats](AVM1_SHARED_OBJECT.md#use-the-local-record-from-as3) ·
[Host fixture](../tests/avm2_player9_host.cpp)

LoaderInfo on the document and its descendants reports intrinsic metadata.
For FWS and CWS the test uses the original file size. The VFS lifecycle test
observes the source of the initiating movie in `OPEN` and verifies that the
loaded child tree shares its own metadata object. The DisVM interpreter and
JIT produced Build and Debug exports. Both FlashVM engines checked the
typed LoaderInfo and source stepping.
[LoaderInfo](AVM2_SWF_LOADER.md#intrinsic-content-metadata) ·
[Build and Debug fixture](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3)

| Linux x86-64 Release profile | Passed SWF 9 tests | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| AGG, image codecs, fonts, StyxRPC disabled | 192 | 1,621 | 0 | 558 |
| AGG, image codecs, StyxRPC, fonts disabled | 183 | 1,547 | 74 | 558 |

Both profiles cover interpreter and JIT. Each Linux/musl `minimal-jit`
profile passed 69 tests under QEMU on x86, ARMv7, ARM64, RV32 and RV64.
Six SDL dummy-driver checks passed for presentation and local storage.
[Cross-build configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

The standalone SDK passed all 252 cases in a second full run. During
the first run, which overlapped the cross builds, four diagnostics cases
reported an uncertain channel outcome and one aggregate client timed out.
All five passed when rerun individually.

The local VFS cases pass for Loader and URLStream. Loader negotiates 256-byte,
8 MiB and 16 MiB messages, with full data replies of 232, 8,388,584 and
16,777,192 bytes. The tests also check short replies and a smaller `iounit`.
The negotiated connection limit and the per-fid `iounit` govern each read.
[Loader VFS test](../tests/styxrpc/avm2-movies.c) ·
[URLStream VFS test](../tests/styxrpc/avm2-url-stream.c)

Three native timeline benchmark runs measured 711–833 µs of CPU time to
open the movie in the interpreter, 39–46 µs per tick and 25–29 µs per
collection. JIT measured 791–1,544 µs, 49–86 µs and 25–60 µs respectively.
Each run opened 200 movies and advanced 1,400 ticks per engine.
[Benchmark command](#timeline-benchmark-and-external-corpus)

Among the 558 declarations without a linked check, 110 are in
`flash.display`, 93 in `flash.net`, 85 in the global package and 73 in
`flash.media`. Remote SharedObject, the remaining AMF3 SOL types and
physical display, input and media device testing remain open.

## v0.2241

The font-enabled profile verifies 1,542 of 2,179 Player 9 declarations,
an increase of 63. The new checks cover the live `Stage.frameRate` clock,
twelve `SimpleButton` accessors, the rest of `XMLDocument` and `XMLNode`,
both typed data interfaces and six local `SharedObject` members.
[Stage and button behavior](AVM2_SCENES_EVENTS.md#stage-clock-and-button-menus) ·
[Local SharedObject](AVM1_SHARED_OBJECT.md#use-the-local-record-from-as3)

The XML fixture checks namespace lookup, declaration defaults, cloning,
insertion and removal. The data fixture compares the typed writer's bytes
to a separately encoded record, then verifies reads and EOF at the expected
offset. Hosted SharedObject tests include a refused flush, retry, save on
context close, reload in a fresh context and clear. Nested AMF0 objects
retain shared references and numeric keys. A movie opened without a
source path uses the local default path.
[XML fixture](../tests/fixtures/avm2/demo/Player9XMLTreeMovie.as) ·
[Data fixture](../tests/fixtures/avm2/demo/Player9DataInterfacesMovie.as) ·
[Storage fixture](../tests/reference/avm2_shared_object.cpp)

| Linux x86-64 Release profile | Passed SWF 9 tests | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| AGG, image codecs, fonts, StyxRPC disabled | 182 | 1,542 | 0 | 637 |
| AGG, image codecs, StyxRPC, fonts disabled | 173 | 1,468 | 74 | 637 |

Both profiles pass in interpreter and JIT modes. The Linux/musl
`minimal-jit` profile passed 57 tests each under QEMU on x86, ARMv7,
ARM64, RV32 and RV64. The native Build and Debug tests execute the
typed Stage property in both engines and check source stepping.
The SDL dummy-driver and paired FlashVM runs exercise the live
clock. SDL also exercises a fixed `--fps` override.
[Build and Debug fixture](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3) ·
[Cross-build configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

The standalone SDK passed 252 tests. Native Loader and URLStream tested
Styx VFS reads. The Loader cases cover negotiated 256-byte, 8 MiB and
16 MiB messages, explicit `iounit` and short replies. Full data replies
in the three negotiated profiles are 232, 8,388,584 and 16,777,192 bytes.
The negotiated connection limit and per-fid `iounit` govern each read.
[Loader cases](../tests/styxrpc/avm2-movies.c) ·
[URLStream cases](../tests/styxrpc/avm2-url-stream.c)

Three native timeline benchmark runs measured 732–945 µs of CPU time to open
the movie in the interpreter, 41–49 µs per tick and 24–31 µs per collection.
JIT measured 879–947 µs, 52–58 µs and 26–29 µs respectively. Each run opened
200 movies and advanced 1,400 ticks per engine.
[Benchmark command](#timeline-benchmark-and-external-corpus)

The largest unmapped groups are `flash.display` (127), `flash.net` (97),
global declarations (85) and `flash.media` (73). SharedObject AMF3 SOL
and remote synchronization remain open. Real display, input and media
devices still need physical acceptance.

## v0.2240

The font-enabled profile verifies 1,479 of 2,179 Player 9 declarations,
an increase of 118. The new cases cover `Stage.invalidate()`,
`TextField.selectedText` and wheel input, all 41 `XMLList` declarations,
all 78 `Date` declarations and all 36 `Socket` declarations. Date tests
run in UTC and a timezone with seasonal transitions.
[Stage](AVM2_SCENES_EVENTS.md#preparing-a-stage-image) ·
[TextField](AVM2_TEXT_REFLECTION.md) · [XMLList](AVM2_XML.md#tree-edits) ·
[Socket](AVM2_SOCKET.md)

| Linux x86-64 Release profile | Passed SWF 9 tests | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| AGG, image codecs, fonts, StyxRPC disabled | 172 | 1,479 | 0 | 700 |
| AGG, image codecs, StyxRPC, fonts disabled | 163 | 1,405 | 74 | 700 |

Both profiles exercised the interpreter and JIT. Each Linux/musl
`minimal-jit` QEMU target passed 45 tests on x86, ARMv7, ARM64, RV32 and
RV64. The native compiler emits `stage` on a display object with an
authored superclass. The DisVM interpreter and JIT built both the
Build and Debug exports, and both FlashVM engines delivered their
render event. The source debugger also checked linked code in both modes.
[Build and Debug fixture](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3) ·
[Cross-build configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

The standalone SDK passed 252 tests, including Unix and TCP pairs and four
SDL dummy-driver presentation tests. The SDL desktop player also ran the
Stage fixture in both modes, with four authored ticks and one additional
presentation. The existing AVM1/AVM2 input, redraw and text-scroll
regressions passed 25 native cases. Loader and URLStream passed their
Styx VFS regression cases. Loader checked 256-byte, 8 MiB and 16 MiB
negotiated messages as well as an explicit `iounit` and short replies.
[Stage host boundary](FVM_STAGE_PREPARE_RENDER.md) ·
[Loader cases](../tests/styxrpc/avm2-movies.c) ·
[URLStream cases](../tests/styxrpc/avm2-url-stream.c)

Three runs of the native timeline benchmark measured 646–738 µs of CPU
time to open, 35–37 µs to advance and 21–24 µs for collection in the
interpreter. JIT measured 765–1,118 µs, 44–83 µs and 24–29 µs
respectively. Each run opened 200 movies and advanced 1,400 ticks per
engine. [Benchmark command](#timeline-benchmark-and-external-corpus)

The largest remaining groups in the member matrix are `flash.display`
(140), `flash.net` (103), global declarations (85) and `flash.media`
(73). Physical display and device testing remains open.

## v0.2239

The Player 9 matrix has 1,361 declarations exercised by passing tests in
the font-enabled profile, an increase of 159. The new cases check Stage
content bounds, child order, event delivery and restricted setters.
TextFormat normalizes numeric values and copies tab positions. URLRequest
exposes its Player 9 request properties and validates the mounted VFS
options before access. The URLStream playback reads numbers, UTF-8,
copied bytes and values in both AMF encodings.
[Stage](AVM2_SCENES_EVENTS.md) · [TextFormat](AVM2_TEXT_REFLECTION.md#textformat-properties) ·
[URLRequest and VFS](AVM2_SWF_LOADER.md#urlrequest-options)

| Linux x86-64 Release profile | Passed SWF 9 tests | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| AGG, image codecs, fonts, StyxRPC disabled | 164 | 1,361 | 0 | 818 |
| AGG, image codecs, StyxRPC, fonts disabled | 157 | 1,319 | 42 | 818 |

Both profiles ran the interpreter and JIT cases. The Linux/musl
`minimal-jit` profile passed 39 selected checks on each QEMU target
x86, ARMv7, ARM64, RV32 and RV64. It included the new source-built SWF 9
movies, native AVM2 checks and the pinned external timeline traces.
[Cross-build configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

The native project check passed with the DisVM interpreter and JIT.
Build and Debug also emitted the inheritance project with typed
TextFormat writes and reads. FlashVM played both exports in both engines.
The conditional-breakpoint documentation check passed with the new
ABC and SWD API entries.
[Build and Debug fixture](../tests/fixtures/avm2/project/inheritance/TextMetricsDocument.as3) ·
[Debugger API](DEBUG_API.md#fvm_debug_set_abc_source_condition)

The standalone StyxRPC SDK suite passed 248 cases across the parallel
run and four serial retries of paired diagnostic and aggregate cases.

Three runs of the timeline benchmark on the StyxRPC profile measured
816–861 µs CPU to load, 45–51 µs to advance and 26–33 µs for collection
in the interpreter. The JIT measured 840–994 µs, 54–74 µs and 27–32 µs
respectively. Each run opened 200 movies and advanced 1,400 ticks per
engine. [Benchmark command](#timeline-benchmark-and-external-corpus)

The largest groups without mapped evidence are `flash.display` (141),
`flash.net` (139), global declarations (134) and `flash.text` (86).

## v0.2238

The Player 9 matrix links 1,202 declarations to cases, up from 772.
The catalogue resolves all 263 definitions and checks 284 static scalar
constants with computed property reads. It takes expected values from
explicit ABC constants and linear literal initializers in the Player 9 SWC.

The new filter cases read and write 75 properties across nine classes and
compare cloned snapshots after mutating the originals. AS3 retains numeric
opacity across construction and cloning. The displacement renderer uses
byte opacity in its native state. The primitive cases check
Math, counted UTF-16 strings, numeric conversion, Boolean methods and
Array search and callbacks. Fixes cover computed native class members,
computed filter access, Boolean methods and the receiver of Array closures.
[Filter fixture](../tests/fixtures/avm2/demo/Player9FilterMembersMovie.as) ·
[Primitive fixture](../tests/fixtures/avm2/demo/Player9PrimitiveMembersMovie.as)

Both Linux x86-64 Release profiles used AGG, the image codecs and JIT.
Cases with an interpreter and a JIT path exercised both.

| Profile | Passed CTest cases | Declarations with a pass | Linked but absent | Unmapped |
| --- | ---: | ---: | ---: | ---: |
| Fonts, StyxRPC disabled | 157 | 1,202 | 0 | 977 |
| StyxRPC, fonts disabled | 150 | 1,155 | 47 | 977 |

The largest groups still without a mapped check are `flash.display` (240),
`flash.net` (165), global definitions (134) and `flash.text` (120).

## v0.2237

URLLoader and URLStream use the owner's VFS queue. The Flex test exercises
pending metadata, progress, EOFError beyond the confirmed prefix, cancellation
and replacement from a callback, URL-encoded fields, empty text and binary
data. The mounted Styx test compares each Tread with AVM2 progress in the
interpreter and JIT.

| Negotiated msize | First chunk | Remainder |
| --- | ---: | ---: |
| 256 bytes | 232 bytes | 61 bytes |
| 8 MiB | 8,388,584 bytes | 61 bytes |

The sequential and multiplexed transports give the same counts. For an empty
file the provider checks EOF on the same fid. Styx negotiation and iounit
select the chunk size. A separate Loader.load regression includes 16 MiB.

Graphics.drawRoundRectComplex draws four independent corners. The Flex test
checks extents and hits at each corner. Dis IDE projects call drawRoundRect
and drawRoundRectComplex through a local Sprite's graphics property and
verify the resulting extents in Build and Debug.

[VFS data loading](AVM2_SWF_LOADER.md#url-data-from-vfs) ·
[Styx regression](../tests/styxrpc/avm2-url-stream.c) ·
[Flex geometry](../tests/fixtures/avm2/demo/GeometryMethodsMovie.as) ·
[Dis IDE project](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3)

## v0.2236

AVM2 TextField character queries use the shared layout with scrolling,
wrapping, direction and password masking. Tests cover UTF-16, combining
clusters, CRLF and selection. Dis IDE Build and Debug exercise typed line
metrics and text constants. The Player 9 matrix links 58 more declarations
to tests.
[Text geometry](AVM2_TEXT_REFLECTION.md#character-geometry) ·
[Flex movie](../tests/fixtures/avm2/demo/TextCharactersMovie.as)

## v0.2235

AVM2 follows Player 9 rotation and nonuniform scaling order in
`Matrix.createBox` and `createGradientBox`. Concatenation of axis-aligned
matrices preserves the finite axis when the other has infinite scale.
Rectangle queries cover NaN, touching edges and empty receivers.
Point normalization preserves coordinates when the length is zero or NaN.
The Flex corpus exercises Transform and maps 54 additional declarations.
The Dis IDE Build and Debug project covers 11 container methods, child order,
`numChildren` and call arity diagnostics.
[Flex movie](../tests/fixtures/avm2/demo/GeometryEdgesMovie.as) ·
[Dis IDE project](../tests/fixtures/avm2/project/inheritance/GeometryDocument.as3)

## v0.2234

Build and Debug cover event accessor overrides, inherited property sides,
lexical `super` and diagnostics for a wrong getter type or a forbidden setter
on `stageX`. The Flex movie exercises literal and computed names, event
payloads and clones. The Player 9 matrix links 656 of 2,179 declarations.
[Flex fixture](../tests/fixtures/avm2/demo/EventAccessorMovie.as) ·
[Dis IDE project](../tests/fixtures/avm2/project/inheritance/EventDocument.as3)

## v0.2233

Three projects exercise constructors for all 22 flash.events bases in
the profile, including 11 MouseEvent and 9 KeyboardEvent arguments. A negative
test requires a source location for an excess argument. Six Build and Debug
movies passed interpreter and JIT playback on x86-64 and under QEMU on i386,
ARMv7, AArch64, RV32 and RV64. The Player 9 matrix remains at 630 of 2,179.

## v0.2232

EventDocument checks strict string, number and reference comparisons,
cancellation without tracing a return value and redispatch through a local.
TimerEvent and FocusEvent subclasses call the full constructors. A seventh
FocusEvent argument is rejected. Both exports passed interpreter and JIT
playback on x86-64 and under QEMU on i386, ARMv7, AArch64, RV32 and RV64.
Player 9 coverage remains 630 of 2,179. Hardware acceptance remains open.

## v0.2231

- An authored subclass can initialize a native Event or EventDispatcher and
  keep typed fields on the same logical receiver. Redispatch uses its virtual
  `clone()`. The nested-delivery check compares both targets, cancellation,
  clone payload identity and dispatch through `IEventDispatcher`.
  [Event movie](../tests/fixtures/avm2/demo/EventSubclassMovie.as) ·
  [Inheritance help](AVM2_INHERITANCE.md#native-event-bases)
- The native AS3 source project builds Event, ProgressEvent and EventDispatcher
  subclasses in Build and Debug. It plays both exports, checks their source
  entries and rejects an incorrect clone signature and a missing Event type
  argument. [Project checker](../../disVM/runtime/test_as3_inheritance.py)
- Runtime lookup covers all 26 Player 9 Event constants. The behavior matrix
  links 630 of 2,179 declarations to a test. [Behavior mapping](../scripts/swf9_behavior_cases.py)

On x86-64, 140 SWF 9 checks passed with StyxRPC and 146 passed with FFmpeg
and fonts without StyxRPC. Native AS3 Build and Debug passed with the DisVM
interpreter and JIT, and FlashVM played both exports in both engines. The
94 FIR checks, 21 standalone Styx checks and 92 StyxRPC checks passed.
The Loader VFS regression checked negotiated sizes of 256 bytes, 8 MiB and
16 MiB, including a 32 MiB proposal that negotiated down to 16 MiB.
[Loader test](../tests/styxrpc/avm2-movies.c)

Each of i386, ARMv7, AArch64, RV32 and RV64 passed 74 checks and the
conditional ABC breakpoint under QEMU. An earlier RV64 run stopped in
`BitmapDissolve_true` with a segmentation fault. The case passed 24
repetitions and the final full RV64 run. The cause remains open. SDL dummy
drivers passed two audio checks and the paired desktop scroll reversal in
both IDE engines.

Open work includes behavior checks for the other 1,549 Player 9 declarations,
remaining ABC and native source gaps, independent movies and performance
measurements, and acceptance on physical display, input, audio and video devices.

## v0.2230

- Both sides of the FlashVM and DisVM exchange accept a new detached graph
  for review. The creator publishes an approved replacement through its own
  fid. The paired test covers wrong-class refusal, graph aliases and cycles,
  a stale revision and the subsequent ordinary cell and timer handshake.
  [Protocol](../../lib/styxrpc/reference/named_cell.md) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/avm2_cells.b)
- The class graph includes 24 KiB of counted UTF-8. A `Tclunk` sent during
  movie startup previously hit the request and flush deadlines while the
  peer was serving the reverse lane. Cancellable closes on paired watchable
  carriers now wait for acknowledgement or explicit cancellation. The native
  Styx fixture withholds `Rclunk` past both earlier deadlines and then walks
  another fid on the same connection.
  [Close contract](../../lib/styx/docs/reference/styxclientclunkcancel.md) ·
  [Native regression](../../lib/styx/tests/message_size.c)
- The event corpus adds traces for `Event.formatToString`, keyboard and pointer
  formatting, typed input clones and constructed `ProgressEvent` values.
  The catalogue links 597 of 2,179 declarations to a test.
  [Event movie](../tests/fixtures/avm2/demo/EventsMovie.as)

The 24 KiB case passes over Unix and TCP in both the interpreter and JIT.
On x86-64, 138 SWF 9 checks pass with StyxRPC and 144 pass in the profile
with FFmpeg and fonts. Native AS3 Build and Debug, 94 FIR tests and 21
standalone Styx checks pass. The independent StyxRPC suite passes 92 checks.
Two SDL audio tests pass with dummy devices.
QEMU runs 72 SWF 9 checks and the conditional ABC breakpoint on each of
i386, ARMv7, AArch64, RV32 and RV64.

Open work includes behavior checks for the other 1,582 Player 9 declarations,
authored subclasses of native `Event`, and physical display, input, audio
and video acceptance.

## v0.2229

- Styx carries the entire FVMG of an authored cell. DisVM reads two
  successive graphs, checks a field, shared cyclic edges and counted
  text with NUL, and conditionally reinstalls the earlier snapshot.
  The issuer restores the exact class and an AVM2 task uses the same
  lease to publish a third graph. The reverse exchange checks reading
  and replacing a snapshot from FlashVM. The registry rejects modified
  bytes with a valid checksum, evicted frames and stale revisions.
  [Protocol](../../lib/styxrpc/reference/cell_create_typed_until.md) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/avm2_cells.b)
- `TimerEvent.toString()` reports the type, flags and event phase. Both
  Flex builds check construction, cloning of script-created and delivered
  timer events, and the clean target and cancellation state of a clone.
  The Player 9 matrix links 534 of 2,179 declarations to a test.
  [Movie](../tests/fixtures/avm2/demo/TimersMovie.as) ·
  [Observed Flash trace](https://stackoverflow.com/questions/5047265/as3-tracing-a-class-extended-from-the-event-class)

On x86-64, 138 SWF 9 checks passed with StyxRPC and 144 with FFmpeg
and fonts without StyxRPC. The 88 SDK checks, 94 FIR tests and native AS3
Build and Debug passed. The paired exchange passed over Unix and TCP in
both modes. With SDL's dummy driver, the paired IDE checked dirty editor
close, debugger shelves and scroll reversal at the desktop edge.

QEMU ran 72 checks and the conditional ABC breakpoint on each of i386,
ARMv7, AArch64, RV32 and RV64. The first RV64 run had two crashes in
`VideoSizing_true` and `LoaderStream_false`. Both passed ten repeated runs
and the entire 72-case run then passed.

An additional paired run with 24 KiB of counted text in one class slot
completed the authored graph exchange. Its subsequent ordinary cell and
timer handshake timed out. That combined stress scenario remains open.

Open work includes newly authored replacements for a peer-owned cell, behavior
tests for the other 1,645 Player 9 declarations, and physical display,
input, audio and video acceptance.

## v0.2228

- Named Styx channels can carry a class-typed lease across processes. A
  remote lease reads an opaque snapshot marker or null, can clear the cell
  with an ordinary or conditional write, and can forward the lease. The
  issuing AVM2 process keeps the authored value and recovers the exact typed
  reference on return. Only the creator fid can publish a non-null marker.
  The paired check then replaces the value in a local AVM2 task while the
  DisVM lease remains open.
  [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9) ·
  [C and DisVM protocol](../../lib/styxrpc/reference/cell_create_typed_until.md)
- `BitmapData.pixelDissolve` uses the AVM2 argument signature, including
  defaulting a zero pixel count and raising TypeError for a negative count.
  A partial copy plus a second call with the returned seed produces the
  expected full bitmap. In-place fill checks alpha and ignores destination
  coordinates. The fixture checks these results independently of the
  order of partially changed pixels.
  [SWF 9 fixture](../tests/fixtures/avm2/demo/BitmapDissolveMovie.as) ·
  [ActionScript reference](https://airsdk.dev/reference/actionscript/3.0/flash/display/BitmapData.html)
- Date checks cover local and UTC carry, leap days, negative time, parsing,
  the read-only `Date.length` constant and AMF dates. CTest runs the movies
  in UTC and, on Unix, with explicit daylight-saving rules. The timer
  fixture checks repeat-count changes, delay, callback order, cancellation
  and redraw. Player 9 resolves all 263 definitions and links 531 of
  2,179 member declarations to behavior checks.
  [Date](../tests/fixtures/avm2/demo/DateMovie.as) ·
  [Timer](../tests/fixtures/avm2/demo/TimersMovie.as) ·
  [Behavior cases](../scripts/swf9_behavior_cases.py)

On x86-64, 138 SWF 9 tests passed with StyxRPC and 144 with FFmpeg and
fonts without StyxRPC. Seven native project and runtime checks and 94 FIR
tests passed. The authored exchange passed over Unix and TCP with both
engines. The independent C SDK also checked creator and attached fids
against the native DisVM registry in both modes and transports. All 27
standalone SDK tests passed. The Loader test measured full replies of 232,
8,388,584 and 16,777,192 bytes at negotiated sizes of 256 bytes, 8 MiB and
16 MiB. Eleven SDL dummy-driver cases passed. The paired IDE debugger,
dirty editor close and desktop overscroll cases passed in both modes.
[Loader test](../tests/styxrpc/avm2-movies.c)

i386, ARMv7, AArch64, RV32 and RV64 each passed 72 QEMU cases and the
conditional ABC debugger check. Both native task exports played in the
interpreter and JIT on each target.

The [timeline benchmark](#timeline-benchmark-and-external-corpus) ran three
x86-64 samples for each engine and profile, with 200 movies and 1,400 ticks
per sample. Values are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,197–1,311 | 57–67 | 36–46 |
| StyxRPC | JIT | 1,443–1,995 | 84–130 | 39–62 |
| FFmpeg and fonts | Interpreter | 1,029–1,539 | 48–74 | 34–50 |
| FFmpeg and fonts | JIT | 1,233–1,718 | 66–100 | 33–45 |

Remaining release work includes reading and replacing complete authored
objects from another process, extending behavior evidence for the other
1,648 Player 9 declarations, and acceptance on physical display, input,
audio and video devices.

## v0.2227

- AVM2 tasks and local channels carry class-typed `Ref` leases within one
  process. Each write checks the exact copied ABC declaration and publishes
  a snapshot that every current holder can restore. Tests cover a valid
  derived instance, a same-name class in a separate domain and rejection of
  a newly loaded class absent from another holder. The old value survives
  rejected writes and rejected task launch.
  [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9) ·
  [Worker regression](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)
- Native Build and Debug capture a `Payload` activation slot. The task
  replaces the value and returns the lease. A write through that lease
  updates the original local variable. With StyxRPC attached, a local
  class cell works in the same worker session as primitive Styx cells.
  [Build and Debug regression](../tests/fixtures/avm2/project/asinc/DefaultsDocument.as3) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/StaticCellMovie.as)
- All 263 Player 9 definitions resolve. Behavior tests are linked to 457
  of 2,179 declarations. New corpus entries check binary interfaces,
  byte order, Latin-1 and UTF-8 bytes, AMF0 and AMF3, and RegExp flags
  and matching. The flood-fill fixture checks the complete RGBA frame
  after fills through connected pixels and against a closed boundary.
  [Behavior links](../scripts/swf9_behavior_cases.py) ·
  [Pixel fixture](../tests/fixtures/avm2/demo/BitmapFloodPixels.as)

On x86-64, 133 SWF 9 tests passed with StyxRPC and 139 with FFmpeg and fonts
in the profile without StyxRPC. Five native project and runtime checks,
94 FIR tests, 27 standalone StyxRPC SDK tests and 11 SDL dummy-driver
checks passed. The paired live-cell tests passed in both engines over
Unix and TCP. The Loader regression checks full read replies of 232,
8,388,584 and 16,777,192 bytes at negotiated sizes of 256 bytes, 8 MiB
and 16 MiB in sequential and multiplexed Styx.
[Loader regression](../tests/styxrpc/avm2-movies.c)

i386, ARMv7, AArch64, RV32 and RV64 passed 67 cases each under QEMU, the
conditional ABC debugger check, and both native task exports in the
interpreter and JIT. An earlier AArch64 matrix run reported two
segmentation faults during navigation tests. Both tests then passed 15
replays each and the complete sequential run passed.

The [timeline benchmark](#timeline-benchmark-and-external-corpus) ran three
x86-64 samples for each engine and profile. Each sample opened 200 movies
and advanced 1,400 ticks. Times are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,183–1,818 | 50–80 | 34–48 |
| StyxRPC | JIT | 1,307–2,070 | 70–131 | 36–58 |
| FFmpeg and fonts | Interpreter | 1,141–1,813 | 52–95 | 36–61 |
| FFmpeg and fonts | JIT | 1,385–1,724 | 84–101 | 39–52 |

Remaining release checks include class-typed cells between processes over
Styx, behavior coverage for the 1,722 declarations without linked tests,
and acceptance on physical display, input, audio and video devices. An
interprocess class cell needs a shared declaration identity and write
validation at the owner of the declaration.

## v0.2226

- Build and Debug compile inline tasks nested in other tasks. The fixture
  checks inherited accessors and base dispatch via `super`, virtual calls
  via `this`, and an alias to the same worker receiver. It also checks a
  nested detached block with a live local cell.
  [Compiler service](../../ide/COMPILER-SERVICE.md) ·
  [Build and Debug fixture](../tests/fixtures/avm2/project/asinc/DefaultsDocument.as3)
- `Ref.lexical(name)` binds the nearest named activation slot in precompiled
  ABC. Flex builds exercise typed writes, shadowing, persistence after return,
  dynamic scopes and rejection of consts. Passing a class-typed cell to an
  AVM2 task raises a catchable type error while the original slot keeps its value.
  [Ref.lexical](AS3_REF_LEXICAL.md) ·
  [Class identity test](../tests/fixtures/avm2/demo/WorkerDomainsMovie.as)
- All 263 Player 9 definitions resolve. Behavior tests are linked for 400
  of 2,179 declarations. The reference for `BitmapData.scroll` compares the
  full RGBA frame at zero tolerance after two overlapping diagonal shifts and
  two shifts with no overlap. The added links also cover bitmap fill drawing
  and the ByteArray operations used in pixel transfers.
  [Catalogue](../scripts/check_swf9_definitions.py) ·
  [Pixel fixture](../tests/fixtures/avm2/demo/BitmapScrollPixels.as)

On x86-64, 129 SWF 9 tests passed with StyxRPC and 135 with FFmpeg and fonts
in the profile without StyxRPC. Five native project and runtime checks,
94 FIR tests and 27 standalone StyxRPC SDK tests passed. The paired live
cells passed over Unix and TCP in both engines. In the corresponding
`Loader.load` profiles, full replies held 232 bytes, 8,388,584 bytes
and 16,777,192 bytes at negotiated sizes of 256 bytes, 8 MiB and 16 MiB.
The test checks the exact progress after each reply in sequential and
multiplexed Styx. A repeated native corpus build scheduled no work.
[Loader regression](../tests/styxrpc/avm2-movies.c)

i386, ARMv7, AArch64, RV32 and RV64 passed 64 cases each under QEMU, plus
the conditional ABC debugger check and playback of both native task exports
in the interpreter and JIT. The SDL dummy drivers passed 11 frontend checks
covering the retained frame, lifecycle, wheel, cursor and audio queue.

The [timeline benchmark](#timeline-benchmark-and-external-corpus) ran three
x86-64 samples for each engine and profile. Each sample opened 200 movies
and advanced 1,400 ticks. Times are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,734–2,232 | 84–115 | 61–70 |
| StyxRPC | JIT | 2,179–3,166 | 107–150 | 55–70 |
| FFmpeg and fonts | Interpreter | 1,509–2,312 | 63–101 | 41–67 |
| FFmpeg and fonts | JIT | 1,873–2,783 | 103–166 | 52–71 |

Remaining work includes transfer of class-typed cells across VMs, continued
Player 9 behavior coverage for the 1,779 declarations without a linked test,
and acceptance on physical display, input, audio and video devices. Class-typed
cells need portable declaration identity and validation in the owning domain
for writes over a local or Styx lease.

## v0.2225

- **Compiler and tasks.** Build and Debug compile block statements, block
  expressions and anonymous task functions inside class methods and
  constructors. The test samples a captured local twice, including after
  its defining method returns. It checks defaults, packed rest, capture
  and argument alias rules, and a live `Ref` written after immediate owner
  collection. A launch with seven formal values also carries its capture
  Array. [Compiler service](../../ide/COMPILER-SERVICE.md) ·
  [Build and Debug fixture](../tests/fixtures/avm2/project/asinc/DefaultsDocument.as3)
- **Playback.** All 263 Player 9 definitions resolve. Behavior tests are
  linked for 383 of 2,179 declarations, including 29 new links for scene
  navigation, reflection and channel copying. The `BitmapData.copyChannel`
  reference compares the full RGBA frame at zero tolerance after copying
  red into green across the destination's left edge.
  [Catalogue](../scripts/check_swf9_definitions.py) ·
  [Pixel fixture](../tests/fixtures/avm2/demo/BitmapChannelPixels.as)

On x86-64, 126 SWF 9 tests passed with StyxRPC and 132 with FFmpeg and fonts
in the profile without StyxRPC. Five native project and runtime checks,
94 FIR tests and 27 standalone StyxRPC SDK tests passed. The paired live
cells passed over Unix and TCP with both execution engines. The loader
cases cover sequential and multiplexed Styx with negotiated sizes of
256 bytes, 8 MiB and 16 MiB. A repeated native corpus build scheduled no work.

i386, ARMv7, AArch64, RV32 and RV64 passed 62 cases each under QEMU, plus
the conditional ABC debugger check and playback of both task SWFs from
Build and Debug in both engines.

The x86-64 [timeline benchmark](#timeline-benchmark-and-external-corpus)
ran three samples per engine in each profile, with 200 opens and 1,400 advances
in each sample. Times are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,126–1,240 | 51–60 | 36–38 |
| StyxRPC | JIT | 1,350–1,476 | 74–89 | 36–42 |
| FFmpeg and fonts | Interpreter | 1,121–1,142 | 52–56 | 33–37 |
| FFmpeg and fonts | JIT | 1,350–1,443 | 73–81 | 37–50 |

Open work includes directly nested inline task bodies, inline task access to
`this` and `super`, implicit binding of lexical slots in precompiled ABC,
transfer of class-typed cells between VMs,
remaining Player 9 trace and pixel coverage, and physical-device acceptance.

## v0.2224

- **Compiler and live references.** `ref name` supports mutable primitive
  and authored class locals. Emitted ABC activation traits retain the
  declared type. The project fixture checks writes in both directions,
  rejection of an incompatible class value with the original field
  preserved, and a detached task writing a fractional value into an
  `int` cell. The `asinc name(args);` prefix now accepts a callable held
  by a local variable as well as an imported project function.
  [Compiler service](../../ide/COMPILER-SERVICE.md) · [Ref contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- **Source debugging.** Build and Debug preserve named values for locals
  bound through a private `Ref`. The source breakpoint checks the value
  before assignment and source inspection observes a subsequent write
  through the reference. [Source debugging](AVM2_SOURCE_DEBUG.md)
- **Playback.** All 263 Player 9 definitions resolve. Behavior tests are
  linked for 354 of the 2,179 declarations, including 60 new links for
  events, text records, printing, menus and URLVariables. The full-frame
  clone reference compares transparency and distinct edits in both
  engines at zero tolerance. [Catalogue](../scripts/check_swf9_definitions.py) ·
  [Pixel fixture](../tests/fixtures/avm2/demo/BitmapClonePixels.as)

On x86-64, 125 SWF 9 tests passed with StyxRPC and 131 with FFmpeg and fonts
in the profile without StyxRPC. Both native project checks, 94 FIR tests,
and 27 standalone StyxRPC SDK tests passed. Two SDK cases failed in the
first concurrent run and passed in the full serial rerun. The FlashVM–DisVM
live-cell check passed over Unix and TCP with both execution engines.
The loader regression covered sequential and multiplexed Styx, including
the 256 byte, 8 MiB and 16 MiB configurations.

i386, ARMv7, AArch64, RV32 and RV64 passed 62 cases each under QEMU, plus
the conditional ABC debugger check, the two linked Build and Debug
exports exercising typed cells, and the five-stop local debugger check.

The x86-64 [timeline benchmark](#timeline-benchmark-and-external-corpus)
ran three samples per engine in each profile, with 200 opens and 1,400 advances
in each sample. Times are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 984–1,196 | 46–51 | 29–38 |
| StyxRPC | JIT | 1,214–1,731 | 66–91 | 33–42 |
| FFmpeg and fonts | Interpreter | 1,084–1,470 | 51–69 | 33–47 |
| FFmpeg and fonts | JIT | 1,330–1,628 | 70–85 | 34–41 |

Open work includes lexical `asinc` blocks and anonymous closures, implicit
binding of lexical slots in precompiled ABC, transfer of class-typed cells
between VMs, remaining Player 9 trace and pixel coverage, and acceptance on
physical devices.

## v0.2223

- **Compiler and live references.** Package `asinc function` exports a
  `Task` launcher with defaults and rest. `asinc name(args);` launches an
  imported project function as a detached task. The native Build and Debug
  fixture writes a local through `Ref.value`, writes the cell through
  the original variable and observes a later write by a detached task.
  [Compiler service](../../ide/COMPILER-SERVICE.md) · [Ref contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- **Source debugging.** ABC conditions read named registers and public
  fields stored directly in authored objects. The regression checks a
  condition that matches a public field and a condition that leaves a
  getter unevaluated. [Source debugging](AVM2_SOURCE_DEBUG.md)
- **Playback.** All 263 Player 9 definitions resolve, and 294 of the
  2,179 declarations link to behavior tests, including 64 new E4X links.
  The corpus still checks the six five-tick navigation traces, full
  reference frames and sequential and multiplexed VFS Loader transfers
  at negotiated sizes from 256 bytes through the tested 16 MiB profile.
  [Catalogue](../scripts/check_swf9_definitions.py) · [Loader tests](AVM2_SWF_LOADER.md)

The x86-64 StyxRPC profile passed 124 SWF 9 tests, and the FFmpeg and font
profile without StyxRPC passed 130. Both Build and Debug project tests
passed, along with 94 FIR tests and 27 standalone StyxRPC SDK tests.
The paired live-cell case passed in both engines over Unix and TCP.
i386, ARMv7, AArch64, RV32 and RV64 passed 62 cases each plus the
conditional ABC debugger check under QEMU. RV64 passed the full rerun
after a single SIGSEGV in the first run's statics test. The test then
passed ten consecutive runs.

The x86-64 [timeline benchmark](#timeline-benchmark-and-external-corpus)
ran three samples per engine in each profile, with 200 opens and 1,400
advances per sample. Times are CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,035–1,558 | 48–73 | 33–45 |
| StyxRPC | JIT | 1,325–1,768 | 71–98 | 33–47 |
| FFmpeg and fonts | Interpreter | 1,016–1,281 | 49–57 | 34–36 |
| FFmpeg and fonts | JIT | 1,294–1,502 | 68–126 | 35–38 |

Open work includes lexical `asinc` blocks and closures, typed local
references, implicit binding of precompiled ABC lexical slots, transfer of
class-typed cells between VMs, remaining Player 9 trace and pixel coverage,
and acceptance on physical devices.

## v0.2222

- **Compiler.** Build and Debug compile instance `asinc` methods and pass a
  rest Array alongside fixed parameters. The worker fixture checks that the
  copied receiver and an argument referring to it share identity. It also
  checks defaults, rest order and the original receiver's fields after
  completion. [Compiler service](../../ide/COMPILER-SERVICE.md)
- **Class references.** A `Ref` on a public mutable class- or interface-typed
  field applies the declared assignment check in the owning VM. The
  cross-SWF fixture covers an inherited field, an imported declaration, a
  static field, an incompatible write and clearing a slot. A separate
  case rejects a class with the same qualified name in an unrelated domain.
  The reference retains its declaring domain. [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- **Timeline and video.** Six pinned navigation traces compare five
  complete ticks in both engines. The `VideoSizing` corpus checks
  read-only decoded extents and invalid, zero and restored display
  dimensions. [Corpus registration](../cmake/tests/Swf9Corpus.cmake) ·
  [Navigation references](../cmake/tests/Swf9Reference.cmake)
- **Player 9.** All 263 definitions resolve. Behavioral cases are linked
  for 230 of the 2,179 SDK declarations, including additional Array,
  XMLDocument, XMLNode, URLLoader and URLStream operations.
  [Member catalogue](../scripts/check_swf9_definitions.py)

The x86-64 StyxRPC profile passed 124 SWF 9 tests. The FFmpeg and font
profile with StyxRPC disabled passed 130. The paired FlashVM–DisVM check
passed over Unix and TCP in both engines. FIR and the standalone StyxRPC
SDK passed 94 and 27 tests respectively. i386, ARMv7, AArch64, RV32 and
RV64 passed 62 cases each plus the conditional ABC debugger check under
QEMU. [Port setup](CROSS_LINUX_ZIG.md)

The x86-64 [timeline benchmark](#timeline-benchmark-and-external-corpus)
ran three samples per engine in each profile. The ranges are CPU
microseconds per operation, with 200 opens and 1,400 advances per sample.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,129–1,313 | 50–58 | 36–40 |
| StyxRPC | JIT | 1,241–1,409 | 72–77 | 32–38 |
| FFmpeg and fonts | Interpreter | 982–1,276 | 45–67 | 31–88 |
| FFmpeg and fonts | JIT | 1,149–2,566 | 62–95 | 31–44 |

Open work includes package and lexical `asinc` forms, automatic binding of
ABC lexical slots, transfer of class-typed cells between VMs, broader
Player 9 trace and pixel coverage, and acceptance on physical devices.

## v0.2221

- **AS3 compiler.** Build and Debug lower `static asinc function` into an
  authored launcher and a private worker method. The native project test
  checks optional arguments, worker execution, and separation of the
  copied object and static state from the owner.
  [Compiler contract](../../ide/COMPILER-SERVICE.md)
- **Styx cells.** A primitive typed `Ref` can publish its cell through Styx.
  The session checks the type on replacement and revision-checked commit.
  A rejected value preserves the existing contents and revision.
  [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- **Verifier and debugger.** ABC source breakpoints accept conditions on
  local names and `$return` in the interpreter, JIT and Dis IDE preview.
  Source steps and pauses remain independent. Verification rejects
  `getslot` on a value known to be XML or XMLList after `checkfilter`.
  [Source debugging](AVM2_SOURCE_DEBUG.md)
- **Focus.** The original `focus_events_code` trace compares assignment
  and clearing of Stage focus across Sprite, MovieClip, TextField and
  SimpleButton. Shape subclasses and FocusEvent field formatting are
  exercised by the same film. A separate corpus case checks reentrant
  focus and `useHandCursor` properties in both Flex variants.
  [Pinned fixture](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/focus_events_code)
- **Loader.** A 128 KiB Styx session with `Ropen.iounit` of 333 bytes
  returns a 2,048-byte movie in six 333-byte replies and one 50-byte reply.
  Both session types still check EOF. Unloading a parent cancels a task
  in the nested loaded movie and suppresses its completion callback.
  [Loader checks](AVM2_SWF_LOADER.md#reproduce-the-playback-test)
- **Player 9 and media.** All 263 SDK definitions resolve and 170 of the
  2,179 declarations link to behavioral tests. Independent source traces
  check `Video` construction and `BitmapData.colorTransform` bounds.
  Full 640 × 480 frames match the H.263, VP6 and VP6A references within
  4, 3 and 3 channel levels. VP6A converts decoded pixels to straight
  alpha before the renderer stores them with premultiplied alpha.
  [Member catalogue](../scripts/check_swf9_definitions.py) ·
  [Reference fixtures](../tests/fixtures/avm2/README.md)
- **Native checks.** The profile with StyxRPC passes 122 SWF 9 corpus
  and reference checks. The FFmpeg and font profile with StyxRPC disabled
  passes 128. The standalone StyxRPC SDK passes 27 checks. FlashVM and DisVM
  exercise typed cells through Unix and TCP in both engines. All 94 FIR tests
  pass. The player runs audio checks with SDL dummy and disk drivers.
  Camera enumeration without a grant is tested in both engines.
- **Linux ports.** i386, ARMv7, AArch64, RV32 and RV64 each pass 60
  portable CTest cases and the standalone conditional ABC debugger check
  under QEMU. The corpus includes nested Loader lifetime, reentrant focus
  and the Video and BitmapData source traces. The initial RV64 interfaces
  run terminated before producing output. The full rerun passed.
  [Port setup](CROSS_LINUX_ZIG.md)

The x86-64 [timeline benchmark](#timeline-benchmark-and-external-corpus)
ran three samples per engine in each profile, with 200 opens and 1,400
advances per sample. The table shows CPU microseconds per operation.

| Profile | Engine | Open and first frame | Advance | Collect |
| --- | --- | ---: | ---: | ---: |
| StyxRPC | Interpreter | 1,046–1,402 | 49–69 | 32–44 |
| StyxRPC | JIT | 1,250–1,369 | 70–80 | 33–35 |
| FFmpeg and fonts | Interpreter | 1,278–1,472 | 55–82 | 36–48 |
| FFmpeg and fonts | JIT | 1,430–1,719 | 81–109 | 40–50 |

Open work includes behavior tests for the other Player 9 members, wider
timeline, media and debugger parity, class-typed and implicit lexical `Ref`,
additional `asinc` source forms, and acceptance on physical video, input,
audio and camera devices.

### Reproduce the video frame checks

Pass the pinned Ruffle `visual/video/colorconversion` directory as the
third argument to the source fixture builder. The builder preserves the
compiled media and stage tags and copies the original PNGs byte for byte.
Point both reference options at the output directory and use a profile
with MEDIA, IMAGE_CODECS and a rasterizer. Set the Flex and Player 9 SDK
paths as for the source-built corpus above.

```sh
reference="$PWD/build/swf9-source-reference"
sh flashVM/tests/fixtures/avm2/build-source-reference.sh /path/to/avm2 "$reference" \
  /path/to/visual/video/colorconversion
sed 's/^NO_MEDIA$/MEDIA/' flashVM/cmake/profiles/player-images.defs > "$reference/video.defs"
cmake -S flashVM -B build/swf9-video -DFVM_BUILD_TESTS=ON \
  -DFVM_DEFS_FILE="$reference/video.defs" \
  -DFVM_SWF9_SOURCE_REFERENCE_FIXTURES="$reference" \
  -DFVM_SWF9_MEDIA_REFERENCE_FIXTURES="$reference"
cmake --build build/swf9-video --target flashvm_swf9_source_reference
ctest --test-dir build/swf9-video -L '^swf9-media-reference$' --output-on-failure
```

[Pinned video and image references](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/visual/video/colorconversion)

## v0.2220

- **Focus and verifier.** The independent SWF 9 `focus_root_movie` trace
  passes in both engines. The nested Flex closure uses the same bounded
  scope normalization as a named method with an activation. Runtime capture
  still checks the actual duplicated scope before dropping it. Calling a
  display class such as `MovieClip(value)` coerces its argument. `Stage.name`
  reads as null, and script-created Shape, Sprite and MovieClip objects
  receive consecutive default instance names in their context.
  [Scope check](../src/avm2/verify.cpp) · [Display construction](../src/avm2/display_types.cpp)
- **Player 9 and media.** The matrix links verified geometry, records, focus
  and mixer cases to their CTest names. The independent
  `soundmixer_buffertime` trace checks the default and the assigned
  `SoundMixer.bufferTime` value. The setting shares the context's existing
  stream-buffer state. This test exercises the property and signed integer
  storage. [Member matrix](../scripts/check_swf9_definitions.py) ·
  [Pinned fixture corpus](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2)
- **Live cells.** A mutable public instance or static field declared as
  `Boolean`, `Number`, `int`, `uint` or `String` supports a local
  `Ref`. The conversion follows the slot into the worker's heap. The nested
  worker fixture checks a `uint` default, string and negative-number
  writes, aliases and subsequent owner writes. [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9)

Remaining work includes broader per-member behavior evidence, more reentrant
timeline and independent pixel and media comparisons, verifier and debugger
parity, class-typed and lexical reference capture, typed Styx cell transport,
AS3 source async lowering, and physical-device acceptance.

## v0.2219

- **AS3.** Native Build and Debug emit `try/finally` and
  `try/catch/finally`. Normal completion, a thrown value, `return`,
  `break` and `continue` use the same cleanup body. The project fixture
  checks nested cleanup, return operand evaluation and transfer
  replacement. [Compiler contract](../../ide/COMPILER-SERVICE.md#as3-projects)
- **Player 9.** The SDK check writes `player9-members.tsv` in the CMake
  build directory. It records lookup for all 263 catalogue definitions and
  lists 2,179 declared public, AS3-namespace and interface members, including
  constructors, from 201 definitions. Instance and static traits, getters
  and setters use separate rows. A named reference case records the scenario
  to run independently in CTest. Other members are marked `unverified`.
  The inventory covers ABC declarations. Inherited and dynamic members
  require separate coverage. [Catalogue checker](../scripts/check_swf9_definitions.py)
- **Reference movies.** The original Player 9 `focus_stage` and
  `bitmapdata_rectangle_rounding` traces run in both engines. AS3 pixel
  rectangles for `fillRect`, `getPixels` and `setPixels` now round each
  boundary to the nearest integer, ties to even, before clipping. The external
  trace compares the fill pixel by pixel and the ARGB words from `getPixels`.
  [Pinned fixture sources and traces](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2)

Remaining work includes per-member behavior evidence, more reentrant timeline
and external pixel and media comparisons, verifier and debugger parity,
typed and lexical `Ref` capture, source-level async lowering, and
physical-device acceptance.

## v0.2218

- **Stage and display list.** A nested explicit removal of the same child
  from `REMOVED` or `REMOVED_FROM_STAGE` raises Error #2094. The SWF 9 test
  checks the old parent during delivery, the final unlink and a later
  removal of the same child. [Stage fixture](../tests/fixtures/avm2/demo/StageDirectChildren.as)
- **Pixels.** The clipped `BitmapData.applyFilter` color matrix test compares
  every pixel of a 24 × 24 frame. The expected frame is generated from
  rectangle coordinates and explicit RGBA values.
  [Fixture](../tests/fixtures/avm2/demo/ColorMatrixPixels.as)
- **ABC and compiler.** Build and Debug emit an ordered exception table
  with lexical catch bindings, including nested ranges, calls that throw,
  wildcard payloads and an exception raised by an inner handler.
  [Compiler contract](../../ide/COMPILER-SERVICE.md#as3-projects)
- **Extensions.** A class can supply its own public mutable wildcard slot
  as the backing cell of a `Ref`. The paired test checks ordinary writes,
  two aliases, a Limbo write and an `Async.run` update.
  [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- **IDE.** MovieClip and frame editors and floating debugger windows have
  live buttons on the left shelf and matching minimap rectangles. During
  table scrolling the renderer translates cached pixels and defers pending
  updates until the camera stops. [Workspace](../../ide/DESKTOP-WORKSPACE.md)

The x86-64 SWF 9 corpus and references passed 110 checks with StyxRPC and
112 with fonts and media without StyxRPC. Each of the five QEMU targets
passed the 49-check portable set. FIR passed 94 checks and both Dis
dispatch modes produced passing Build and Debug movies in the AVM2
interpreter and JIT. The static slot exchange passed on Unix and TCP.

SDL replay passed the code window and debugger shelf, empty rail hits,
wheel clamping, deferred paint and offscreen pane damage in both modes.

Remaining roadmap items include the per-member Player 9 matrix, additional
reentrant timeline ordering and external pixel and media comparisons,
verifier and debugger parity, typed and lexical reference capture,
source `finally` and async lowering, and physical-device acceptance.

## Current series · v0.2216

- Stage uses the native child list. Insertion, removal, reorder and reparenting
  share the display-list events, frame traversal and input. The original
  `focus_remove` movie is rebuilt with its direct Stage calls and full trace.
  [Stage contract](AVM2_SCENES_EVENTS.md#stage-and-delivery)
- The Stage sibling test checks direct indices, name lookup, stage transitions,
  reparenting and IllegalOperationError #2071 for `Stage.textSnapshot`.
  Its 24 × 24 pixel reference checks a rectangular mask over a Stage sibling.
  [Movie source](../tests/fixtures/avm2/demo/StageDirectChildren.as) ·
  [Trace](../tests/fixtures/avm2/demo/stage-direct-children.txt)
- A writable public instance field declared as `*` can back `Ref`. The
  original field and the remote lease observe the same writes. Ordinary
  local field access observes the cell after transfer to nested tasks.
  [Reference contract](AS_VARIABLE_REFS.md#as3-in-swf-9)
- Native `throw expression;` closes the branch even in a method with a
  declared result. Build and Debug preserve the thrown value in both AVM2
  engines and reject a line break after the keyword.
  [Compiler contract](../../ide/COMPILER-SERVICE.md#as3-projects)

### Reference sources rebuilt as SWF 9

Use the existing pinned source corpus and
[build-source-reference.sh](../tests/fixtures/avm2/build-source-reference.sh).
The unmodified `focus_remove` fixture uses the fonts profile. The Stage
sibling fixture runs on portable builds. The pixel check requires an image
codec and rasterizer. The builder derives the expected RGBA image from the
specified blue background and red masked rectangle.

### Acceptance for v0.2216

The x86-64 build with StyxRPC passed 88 corpus and 21 reference checks.
The x86-64 fonts and media build without StyxRPC passed 89 corpus and
22 reference checks. The FIR suite passed 94 checks. The native Dis IDE
worker and both of its exports passed in both engine modes. The paired
wildcard-field fixture passed over Unix and TCP with interpreter and JIT,
including writes from Limbo and AS3 through the same lease.
The VFS Loader suite covers negotiated sizes of 256 and 500 bytes, 128 KiB,
8 MiB and 16 MiB. The channel agreement and open fid determine the read size.

The portable suite has 49 checks per architecture. It runs natively on
x86-64 and under QEMU on x86, ARMv7, AArch64, RV32 and RV64.
[Port setup](CROSS_LINUX_ZIG.md)

Three x86-64 Release runs without StyxRPC used 200 opens and 1,400 ticks per
engine. Times are CPU microseconds per operation.
[Benchmark setup](#timeline-benchmarks-and-external-corpus)

| Engine | Open and first frame | Tick | GC |
| --- | ---: | ---: | ---: |
| Interpreter | 1,015–1,109 | 48–52 | 33–38 |
| JIT | 1,239–1,632 | 65–77 | 33–41 |

### Open completion checks

| Stage | Work still open |
| --- | --- |
| 0 | Finish mapping individual Player 9 members beyond the definition catalogue. |
| 1 | Compare remaining reentrant timeline and display-list event orderings. |
| 2 | Extend independent pixel checks to filters, authored fonts and media. |
| 3 | Complete ABC verifier and opcode conformance, library members and debugger-player error stacks. |
| 4 | Bind fields with an explicit type and lexical slots to live cells. Verify native task capture syntax and remote launch lifetimes. |
| 5 | Lower source try/catch and remaining constructs. Prove the full edit, Apply and attached-debug workflow. |
| 6 | Run the release matrix on physical graphics, input, audio and video devices. |

## Current series · v0.2215

- Native AS3 Build and Debug compile `switch` with strict case selection,
  a default anywhere in the clause list and fallthrough without evaluating
  the later case expressions. Nested loops and switches have independent
  break targets. A continue in a switch still reaches the enclosing loop.
  [Compiler service](../../ide/COMPILER-SERVICE.md#as3-projects) ·
  [Project fixture](../tests/fixtures/avm2/project/OptionalBase.as3)
- Stage can select an offstage interactive object and clears focus on
  removal of an attached selection. Native display values report their
  class names in implicit string conversion. [Stage focus](AVM2_SCENES_EVENTS.md#mouse-and-keyboard)
- `BitmapData.draw` applies Player 9 alpha and erase blending for display
  sources and preserves destination pixels for BitmapData sources in those
  modes. [Bitmap API](AVM2_BITMAP_TIMER.md#bitmapdata-and-bitmap)
- `getDefinitionByName` raises ReferenceError #1065 with the missing
  definition's local name. `Error.getStackTrace()` returns null in the release
  profile. [Error reference](AVM2_ERROR_STACK_TRACE.md)
- `new Ref(object, key)` accepts existing own public dynamic properties of
  authored dynamic Object classes. Local tasks and StyxRPC preserve the
  published cell. Deletion and recreation of the property leave the peer's
  existing lease on its original cell. [Ref contract](AS_VARIABLE_REFS.md#as3-in-swf-9)

### v0.2215 source references

Keep the four cases below and `edittext_paragraph_methods` under the original
names from the [pinned Ruffle corpus](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2).
The [source fixture builder](../tests/fixtures/avm2/build-source-reference.sh)
uses the local Flex SDK and Player 9 SWC. It keeps reference images and text
in the caller's output directory. Set `FLEX_HOME` and `PLAYERGLOBAL_HOME`
as for the source-built playback corpus above.

| Fixture | Compared behavior | Build detail |
| --- | --- | --- |
| `bitmapdata_draw_alpha_erase` | All 220,000 RGBA pixels at zero tolerance, plus the eight ARGB trace lines. | The document wrapper supplies the MovieClip argument to the original test. |
| `bitmapdata_draw_colortransform` | All 187,500 RGBA pixels with at most one unit per channel, as specified by upstream. | The original test runs at 500 × 375 with LOW quality. |
| `focus_remove` | All 20 focus lines before attachment, after attachment, on removal and after refocusing. | The compiled variant uses the document container for the two placement calls. The Stage list remains host-owned. |
| `try_catch_typed` | All eight independent catch and error lines plus release-mode null. | The wrapper calls the original test. The debugger stack in the expected output is replaced with the Player 9 release result. |
| `edittext_paragraph_methods` | All 257 trace lines of paragraph and markup queries. | The original test uses the same registered fixture font in both engines. |

```sh
reference="$PWD/build/swf9-source-reference"
sh flashVM/tests/fixtures/avm2/build-source-reference.sh /path/to/avm2 "$reference"
cmake -S flashVM -B build/swf9-source \
  -DFVM_BUILD_TESTS=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_SWF9_SOURCE_REFERENCE_FIXTURES="$reference"
cmake --build build/swf9-source --target flashvm_swf9_source_reference
ctest --test-dir build/swf9-source -L '^swf9-source-reference$' --output-on-failure
```

IMAGE_CODECS with a renderer enables the bitmap cases. A FONTS profile enables the focus
and paragraph traces. Both run the typed catch check. The original film
navigation corpus has its own fixture directory and label.
[CTest registration](../cmake/tests/Swf9Reference.cmake)

### Acceptance for v0.2215

The x86-64 StyxRPC build passed 88 source corpus cases and 19 reference cases,
including all 263 Player 9 definitions. The x86-64 build with fonts and media
without StyxRPC passed 89 corpus cases and 20 references. The pixel
comparisons, alpha trace, typed catch, focus and paragraph traces all ran
in the interpreter and JIT in that profile.

x86-64, x86, ARMv7, AArch64, RV32 and RV64 each passed 48 portable checks,
including the typed catch reference. x86-64 ran natively. The other Linux
ABIs ran with QEMU. The new Build and Debug exports ran in both engines on
all six architectures, with 122 native entries per JIT run and no fallback.
DisVM ran the native project checks in both engines. FIR passed all 94 tests.
[Port setup](CROSS_LINUX_ZIG.md) · [Native build](#native-build-and-debug-acceptance)

The paired tests exchanged a live authored slot through Unix socket and TCP
in both engines. Sequential and multiplexed Styx VFS Loader checks passed
at 256 bytes, 500 bytes, 128 KiB, 8 MiB and 16 MiB. The limit comes from each
connection's negotiated size and opened fid. SDL's virtual devices passed
15 checks. Six headless media and five legacy text checks also passed.
[Loader reads](AVM2_SWF_LOADER.md) · [Platform tests](PLATFORM_VALIDATION.md)

Three x86-64 Release samples without StyxRPC each measured 200 opens
and 1,400 advances per engine. Ranges are CPU microseconds per operation.
[Benchmark setup](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 1,112–1,367 | 47–60 | 34–40 |
| JIT | 1,291–1,476 | 69–76 | 34–39 |

### Open checks in v0.2215

| Stage | Work still open |
| --- | --- |
| 0 | Finish the per-member coverage map beyond the definition catalogue. |
| 1 | Verify direct Stage child mutation and remaining reentrant timeline and display-list event orderings. |
| 2 | Expand independent pixel checks to masks, filters and authored media and fonts. |
| 3 | Complete ABC verifier and opcode conformance, library members and debugger-player error stacks. |
| 4 | Bind typed fields and lexical slots to live cells. Verify native AS3 task capture syntax and remote launch lifetimes. |
| 5 | Complete source constructs beyond the checked FIR profile and prove the full source-edit, Apply and attached-debug workflow. |
| 6 | Run the release matrix on physical graphics, input, audio and video devices. |

## Current series · v0.2214

- Native AS3 Build and Debug compile `for…in` and `for each…in`. The
  compiler evaluates the receiver once and emits `hasnext2` with
  `nextname` or `nextvalue`. Playback covers sparse Arrays, nested cursors,
  `continue`, `break` and empty receivers.
  [Compiler service](../../ide/COMPILER-SERVICE.md#as3-projects) ·
  [Project fixture](../tests/fixtures/avm2/project/OptionalBase.as3)
- `TextField.getFirstCharInParagraph` and `getParagraphLength` use the
  counted UTF-16 contents. AVM2 markup applies paragraph, list and break
  tags according to the field's multiline setting.
  [Text API and reference trace](AVM2_TEXT_REFLECTION.md)
- The nested SWF result fixture carries aliased live `Ref` leases alongside
  the new classes, instances and bound methods. The owner and both tasks
  observe and update the same cell.
  [Worker transfer](ASINC_RUN.md) · [Flex fixture](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)
- CTest compares the full pinned `swf_9_goto_in_frame_constructed_handler`
  trace in both engines. [CTest registration](../cmake/tests/Swf9Reference.cmake)

### Acceptance for v0.2214

The x86-64 build with StyxRPC passed 88 source-corpus and 15 reference
checks, including the 263-definition catalogue. The font and media build
without StyxRPC passed 89 corpus and 14 reference checks. The independent
paragraph movie, compiled from the pinned source for SWF 9, matched all
257 trace lines in the interpreter and JIT. Five legacy text checks passed.
[Corpus setup](#source-built-playback-corpus) · [Paragraph fixture](AVM2_TEXT_REFLECTION.md#paragraph-markup-and-reference-playback)

The 47 portable checks and both native-compiler enumeration movies passed
on x86-64, x86, ARMv7, AArch64, RV32 and RV64. The host ran natively and
the other ABIs ran under QEMU. The native Build and Debug suite passed
in both DisVM and FlashVM engines. FIR passed all 94 checks.
[Portable procedure](CROSS_LINUX_ZIG.md) · [Native builds](#native-build-and-debug-acceptance)

Four paired FlashVM/DisVM live-cell checks passed over Unix and TCP.
The sequential and multiplexed Styx VFS checks covered negotiated sizes
from 256 bytes through 16 MiB. SDL dummy drivers passed 15 renderer,
input, audio and MP3 checks. FFmpeg passed six headless audio, video
and NetStream checks. [Loader read sizes](AVM2_SWF_LOADER.md) ·
[Platform checks](PLATFORM_VALIDATION.md)

The x86-64 Release timeline benchmark without StyxRPC used three samples
of 200 opens and 1,400 advances per engine. Times are CPU microseconds
per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 1,013–1,619 | 45–87 | 30–51 |
| JIT | 1,562–2,196 | 91–121 | 42–58 |

Open acceptance includes Player 9 API combinations and pixel parity beyond
the corpus, AS3 constructs outside the native source profile and physical
display, input, audio and video. [Roadmap](AVM2_ROADMAP.md)

<a id="current-series--v02213"></a>

## v0.2213

- An `Async.run` task can relay a nested task's result from a SWF loaded by
  that nested task. The playback check verifies class identity, the original
  base, bound receivers, aliases, cycles and task-local static state.
  [Worker transfer](ASINC_RUN.md) · [Flex fixture](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)
- `TextField.getLineMetrics` returns the layout's font metrics, leading and
  horizontal position. `getLineIndexAtPoint` uses the scrolled viewport.
  The font-enabled SWF checks aligned text, leading, scrolling and RangeError.
  [Text APIs](AVM2_TEXT_REFLECTION.md)
- Native AS3 Build and Debug accept single-statement conditional and loop
  bodies, including nested `else` and `continue` through the counted step.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)
- Six additional pinned traces compare navigation from five event handlers
  and SWF 9 version behavior in both engines.
  [CTest registration](../cmake/tests/Swf9Reference.cmake)

### Acceptance for v0.2213

The x86-64 build with StyxRPC passed 88 source-corpus and 14 reference
checks. The build with fonts and media without StyxRPC passed 89 corpus
and 13 reference checks. Native Build and Debug passed in both DisVM
and FlashVM engines. FIR passed all 94 checks. Four paired FlashVM/DisVM
live-cell checks passed over Unix and TCP.
[Corpus setup](#source-built-playback-corpus) · [Native builds](#native-build-and-debug-acceptance)

The 46 selected portable checks passed on x86-64, x86, ARMv7, AArch64,
RV32 and RV64. The host ran natively and the other Linux ABIs ran under QEMU.
Sequential and multiplexed Styx VFS checks covered negotiated sizes from 256
bytes through 16 MiB. SDL dummy drivers passed 15 renderer, input, audio and
MP3 checks. FFmpeg passed six headless audio, video and NetStream checks.
[Portable procedure](CROSS_LINUX_ZIG.md) · [Loader read sizes](AVM2_SWF_LOADER.md) ·
[Platform checks](PLATFORM_VALIDATION.md)

The x86-64 Release timeline benchmark without StyxRPC used three samples
of 200 opens and 1,400 advances per engine. Times are CPU microseconds
per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 1,105–1,212 | 49–56 | 34–37 |
| JIT | 1,338–1,593 | 71–88 | 35–43 |

Open acceptance includes Player 9 API combinations and pixel parity beyond
the corpus, AS3 constructs outside the native source profile and physical
display, input, audio and video. [Roadmap](AVM2_ROADMAP.md)

<a id="current-series--v02212"></a>

## v0.2212

- `Async.run` delivers queued Loader events before snapshotting the result.
  The fixture loads a SWF into the task's application domain and returns
  an instance, its class and a bound method. It checks cycles, aliases,
  isolated statics and the original base class. A second task receives
  and returns the same class. [Worker transfer](ASINC_RUN.md) ·
  [Flex fixture](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)
- Native AS3 Build and Debug compile Array and Object literals with ordered
  evaluation, nested values, sparse Array indices and identifier, quoted or
  numeric Object keys.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)
- TextField exposes `numLines`, `getLineText`, `getLineLength`,
  `getLineOffset` and `getLineIndexOfChar`. The font-enabled playback test
  covers hard line breaks, wrapping, supplementary characters, password
  display and an invalid line index. [API and limits](AVM2_TEXT_REFLECTION.md)

### Acceptance for v0.2212

The x86-64 image-codec build with StyxRPC passed 88 source-corpus checks
and eight reference checks, including the 263-definition catalogue. The
font and media build without StyxRPC passed 89 corpus and seven reference
checks. AVM1 reference checks passed. Native Build and Debug passed in
both DisVM and FlashVM engines, and FIR passed all 94 checks. The paired
AVM2 live-cell test passed over Unix and TCP in both engines.
[Corpus setup](#source-built-playback-corpus) · [Native builds](#native-build-and-debug-acceptance)

Each of x86-64, x86, ARMv7, AArch64, RV32 and RV64 passed the 40 selected
portable checks. The host ran natively and the other Linux ABIs ran under QEMU.
Sequential and multiplexed Styx VFS checks passed in both engines at 256 bytes,
500 bytes, 128 KiB, 8 MiB and 16 MiB. The read limit uses the negotiated channel
size and the file's `iounit`.
[Portable procedure](CROSS_LINUX_ZIG.md) · [Loader read sizes](AVM2_SWF_LOADER.md)

SDL 2.32.10 with dummy video and audio passed 15 renderer, input, audio and
MP3 checks. The FFmpeg build passed six headless audio, video and NetStream
checks. The x86-64 Release benchmark without StyxRPC used three samples of
200 opens and 1,400 advances per engine. Times are CPU microseconds per operation.
[Platform checks](PLATFORM_VALIDATION.md) · [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 1,213–1,255 | 54–58 | 36–40 |
| JIT | 1,516–1,749 | 82–97 | 40–47 |

Open acceptance includes Player 9 members and pixel parity beyond the tested
corpus, AS3 constructs outside the native source profile and physical display,
input, audio and video. [Roadmap](AVM2_ROADMAP.md)

<a id="current-series--v02211"></a>

## v0.2211

- `RTQName`, `RTQNameL` and late namespace sets resolve protected instance
  names. The ABC fixture checks writes, virtual calls, `super`, protected
  QName operands and rejection outside the permitted scope.
  [Protected traits](AVM2_INHERITANCE.md) · [ABC playback](../tests/avm2_protected_names.cpp)
- Explicit worker arguments can carry classes, instances and bound methods
  from an independent application domain. The Flex fixture loads the same
  class name in two domains, returns both objects and checks exact identity,
  aliases and the original fields. It also checks runtime protected calls
  with virtual dispatch and `super` across the separately loaded plans.
  [Worker transfer](ASINC_RUN.md) · [Flex playback](../tests/fixtures/avm2/demo/WorkerDomainsMovie.as)
- Native AS3 Build and Debug accept local, indexed and grouped constructor
  values. The test verifies evaluation order and the three resulting objects.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)
- Player 9 Matrix playback tests cover `transformPoint`, `deltaTransformPoint`,
  `invert` and `toString`, including a bound method and a typed failure.
  [Geometry playback](../tests/fixtures/avm2/demo/GeometryMethodsMovie.as)

### Acceptance for v0.2211

Linux x86-64 passed 86 source-corpus checks in each image-codec build,
with StyxRPC and without it. The host also passed seven independent navigation
traces, the 263-definition catalogue, the AVM1 reference checks and native
Build and Debug in both DisVM and FlashVM engines. FIR passed 94 checks.
The paired FlashVM/DisVM live-cell check passed over Unix and TCP in both
engines. [Corpus setup](#source-built-playback-corpus) · [Native builds](#native-build-and-debug-acceptance)

Each of x86-64, x86, ARMv7, AArch64, RV32 and RV64 passed the 38 selected
portable checks. The host ran natively and the other Linux ABIs ran under
QEMU. The VFS integration test exercised sequential and multiplexed Styx in
both engines at 256 bytes, 500 bytes, 128 KiB, 8 MiB and 16 MiB. The client
proposed 32 MiB for the 16 MiB negotiation.
[Portable procedure](CROSS_LINUX_ZIG.md) · [Loader read sizes](AVM2_SWF_LOADER.md)

The SDL 2.32.10 dummy drivers passed 15 renderer, input, audio and MP3
checks. The headless FFmpeg profile passed six audio, video and NetStream
checks. Three x86-64 Release samples without StyxRPC used 200 opens and
1,400 advances per engine per sample. Times are CPU microseconds per operation.
[Platform checks](PLATFORM_VALIDATION.md) · [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 618–792 | 32–45 | 22–30 |
| JIT | 649–949 | 36–58 | 21–30 |

Open acceptance includes Player 9 members and pixel parity beyond the tested
corpus, AS3 constructs outside the native source profile, transfer of plans
first loaded inside a worker, and display, input, audio and video on physical
devices. [Remaining work](AVM2_ROADMAP.md)

<a id="current-series--v02210"></a>

## v0.2210

- Protected methods, accessors and inherited fields keep their defining
  traits across SWF plans. Virtual calls follow the receiver and `super`
  follows the declaring class. Imported interfaces use exact inherited
  definitions, including qualified accessors. Overrides can refer to a type
  exported by a third visible SWF. [Inheritance contract](AVM2_INHERITANCE.md)
- `Async.run` restores authorized plans, instance field tables, class
  tokens and bound methods in the worker heap. The fixture checks aliases,
  cycles and separation of the worker's field edits from the owner.
  [Worker transfer contract](ASINC_RUN.md) · [Worker fixture](../tests/fixtures/avm2/demo/WorkerDomainsMovie.as)
- The native AS3 compiler emits late type queries for computed right
  operands of `is` and `as`. The interpreter and JIT report the corresponding
  type errors when an operand fails class conversion.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)
- Display objects expose `scale9Grid` and Stage exposes `quality`. Point
  factory methods and Rectangle point variants run through Player 9 dispatch.
  [Scale9 replay](../tests/fixtures/avm2/demo/ScaleGridMovie.as) · [Geometry replay](../tests/fixtures/avm2/demo/GeometryMethodsMovie.as)
- Both Styx paths verify all five Loader transfer profiles in each engine,
  including the 32 MiB proposal that negotiates 16 MiB.
  [Mounted Loader](AVM2_SWF_LOADER.md)

### Acceptance for v0.2210

The x86-64 image-codec builds passed 86 source-corpus checks with StyxRPC
and 86 without it. Seven pinned navigation traces and all 263 catalogue
definitions passed in both engines. Both Flex builds of 16 external E4X
fixtures matched their reference traces. Native DisVM Build/Debug passed
in both engines, FIR passed 94 checks and the paired live-cell suite
passed over Unix and TCP.
[Source corpus and catalogue](#source-built-playback-corpus) · [Navigation corpus](#timeline-benchmark-and-external-corpus)

All six Linux ABIs passed the 37 selected portable checks. The host ran
natively and the other five ABIs ran under QEMU. The shared-domain fixture
reconstructs its embedded SWFs in big-endian words to keep the independent
Flex variants practical under emulation.
[Cross-port procedure](CROSS_LINUX_ZIG.md)

One AArch64 scalar run crashed during the concurrent QEMU run. Thirty
isolated repetitions and a sequential run of the full selection passed.

The headless MEDIA profile with the pinned FFmpeg SDK passed six authored
audio and video, NetStream and decoder checks. The SDL profile passed
15 tests of input, renderer lifecycle, audio queues and MP3 output using
dummy drivers. The wheel-position regression passed with SDL 2.26.5 and
2.32.10.
[Platform validation](PLATFORM_VALIDATION.md)

Three x86-64 Release samples with image codecs and without StyxRPC used
200 opens and 1,400 advances per engine per sample. Times are CPU
microseconds per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 593–639 | 27–32 | 20–22 |
| JIT | 682–1,031 | 38–63 | 22–34 |

Remaining work includes runtime-qualified protected names, worker graph
transfer from unrelated domains and plans created inside the worker,
the remaining Player 9 and AS3 source gaps, and physical display, input,
audio and video acceptance.
[Release criteria](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance)

## Current series · v0.2209

- Loader resolves a public authored base in the selected or parent
  application domain before attaching the new SWF. The shared-domain test
  exercises superclass arguments, public overrides and accessors, inherited
  fields, exact class identity, an isolated-domain rejection, and execution
  after unloading the original content.
  [Inheritance](AVM2_INHERITANCE.md#bases-from-another-swf) · [Expected trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)
- Coco/R and FIR emit `instanceof` in Build and Debug. The native project
  checks class tokens, evaluation order, a native ancestor, an unrelated
  type and a null receiver.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance for v0.2209

The x86-64 image-codec profile passed 78 source-corpus checks with StyxRPC
and 78 without it. The mounted Loader test verified 256-byte and 8 MiB
sessions on both Styx paths and a negotiated 16 MiB session. Both native
DisVM Build/Debug modes, 94 FIR tests and seven pinned SWF 9 navigation
traces passed. The paired worker and live-cell suite passed over Unix
and TCP in the interpreter and JIT.

The Linux portable suite passed 22 selected checks on each of the six
ABIs, including the updated shared-domain fixture in both Flex variants.
The host ran natively and the other five targets ran under QEMU.
[Cross-port procedure](CROSS_LINUX_ZIG.md#swf-9-playback-suite-for-v02208)

Three x86-64 Release samples with image codecs and without StyxRPC used 200
opens and 1,400 advances per engine per sample. Times are CPU microseconds
per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 597–699 | 30–37 | 22–25 |
| JIT | 718–858 | 42–53 | 24–28 |

Remaining work includes protected overrides and additional interface and
signature imports, worker graphs that carry more than one plan, the
outstanding Player 9 and AS3 source gaps, and physical display, input,
audio and video acceptance.
[Release criteria](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance)

## Current series · v0.2208

- `SymbolClass` binds re-exported sprites, buttons and embedded faces using
  importer-local IDs. The test checks timeline placement and `new`, hit
  geometry, the original source location and rejection of a mismatched class.
  [Shared libraries](SWF_IMPORT_ASSETS.md) · [Native fixture](../tests/swf_import_assets.cpp)
- Public dynamic string names use the instance's actual storage across SWFs.
  The shared-domain test checks membership, both forms of enumeration, a
  hidden property and both computed and named deletion. Fixed public traits
  remain accessible. [Expected trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)
- Coco/R parses `in` at relational precedence. FIR and the native ABC backend
  evaluate both operands in order and emit the membership instruction. The
  playback test checks evaluation order, precedence and a stored `false` value.
  [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance for v0.2208

The x86-64 source corpus passed 74 checks with StyxRPC and 78 with the
image-codec profile. The mounted Loader test passed in both engines, including
the multiplexed and sequential 256-byte and 8 MiB cases, the negotiated
16 MiB case, cancellation and fid cleanup. Native Build and Debug passed in
both DisVM modes, FIR passed 94 tests, and all four Unix/TCP paired worker
runs with DisVM passed. Seven pinned SWF 9 navigation traces matched in both
FlashVM engines. The independent catalogue check resolved all 263 Player 9
definitions. Nine native media and AVM1 checks passed, and eight pinned AVM1
traces for SWF 5–8 matched the reference output.
[External fixtures](#timeline-benchmark-and-external-corpus) · [AVM1 reference fixtures](SWF_REFERENCE_RUNNER.md) ·
[Mounted Loader](AVM2_SWF_LOADER.md)

The portable suite passed 22 selected checks on each of the six Linux ABIs.
The five foreign targets ran under QEMU with the minimal JIT profile. The
x86-64 host used AGG and StyxRPC. [Cross-port acceptance](CROSS_LINUX_ZIG.md#swf-9-playback-suite-for-v02208)

Three x86-64 Release samples with image codecs and without StyxRPC used 200
opens and 1,400 advances per engine per sample. Times are CPU microseconds
per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 807–1,431 | 41–73 | 29–45 |
| JIT | 1,162–1,889 | 76–114 | 35–43 |

Cross-SWF inheritance and overrides, cross-plan worker transfers, remaining
Player 9 and AS3 source gaps, and physical display, input, audio and video
acceptance are still open. [Release criteria](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance)

## Current series · v0.2207

- Tab delivers `KEY_FOCUS_CHANGE` when the only eligible object already has
  focus. Cancellation and a listener-driven focus change follow the normal
  event path. [Focus contract](AVM2_SCENES_EVENTS.md)
- The SWF 9 asset importer reuses the native VFS dictionary for visual assets.
  The regression covers asset aliases, re-export, pixels, missing and cyclic
  imports, and the script boundary. [Asset checks](../tests/swf_import_assets.cpp)
- Public fields, methods and accessors on objects from another SWF resolve in
  the receiver's defining plan. `StyleSheet.parseCSS` retains earlier properties
  when a selector is parsed again and preserves comment-like text inside quoted
  values. [Shared-domain trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt) ·
  [Player 9 service trace](../tests/fixtures/avm2/demo/player9-services.txt)
- Same-plan bound class methods can travel through worker arguments, captures
  and results. The callable keeps aliases to its copied receiver and binds to
  the receiving heap's verified method. [Worker contract](ASINC_RUN.md)
- Synchronous Styx VFS operations wait within their RPC deadline if cleanup
  occupies every tag. Cancellation during admission releases the operation
  before any request is sent. The paired test runner collects both peers' output
  concurrently. [Wire regression](../../lib/styxrpc/tests/vfs_stream_pressure.inc) ·
  [Paired output regression](../../lib/styxrpc/tests/flashvm/test_paired_output.py)
- Native AS3 Build and Debug compile `typeof` through Coco/R, FIR and ABC. The
  regression checks value categories and one evaluation of a side-effecting
  operand. [Project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance

Linux x86-64 passed 74 SWF 9 corpus cases with StyxRPC and 78 with image
codecs. The 24 host checks covered AVM1 playback, mounted Loader and native
Build/Debug in both engines. Eight image and asset checks passed in the codec
profile. The bound-method graph ran with real DisVM through Unix socket pairs
and TCP in both engines. Sixty-six additional TCP JIT runs completed after the
tag-admission change. Five standalone StyxRPC tests covered tag pressure,
cancelled transfers and paired output. All 263 Player 9 definitions resolved,
and 94 FIR tests passed. [Corpus commands](#source-built-playback-corpus) ·
[Build/Debug commands](#native-build-and-debug-acceptance)

Three x86-64 Release timeline samples with image codecs and without StyxRPC
used 200 opens and 1,400 advances per engine per sample. Times are CPU
microseconds per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 856–1,073 | 43–58 | 27–37 |
| JIT | 1,016–1,286 | 61–80 | 27–32 |

Cross-SWF inheritance and overrides, class binding for imported artwork,
cross-plan worker transfers and remaining Player 9 and AS3 source gaps are
open. The x86, ARMv7, ARM64, RV32 and RV64 test runs require target toolchains
and execution adapters. Physical display, audio, input and video still require
device acceptance. [Port matrix](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

## Current series · v0.2206

- Sequential Styx runs path lookup, open, stat, reads and fid cleanup on a
  worker. A held reply leaves playback and input active. Cancellation from root
  replacement suppresses publication and releases the fid after the sequential
  RPC finishes. The mounted test checks both wire paths at 256 bytes and 8 MiB.
  [Loader contract](AVM2_SWF_LOADER.md) · [Mounted test](../tests/styxrpc/avm2-movies.c) ·
  [Standalone VFS contract](../../lib/styxrpc/VFS_STREAMS.md)
- Loader decodes a single full-canvas GIF and Huffman JPEG incrementally into
  private RGBA buffers. The tests split GIF and JPEG byte by byte and exercise
  `Loader.load` with seven-byte replies, exact pixels and terminal events.
  Arithmetic-coded JPEG starts its scans after the complete input arrives.
  [Codec tests](../tests/image_codecs_avm2_stream.cpp)
- Typed catches, accessor results and slots can use the class identity of
  a sibling SWF. The shared-domain film checks nonmatching catches, null
  defaults, identity and TypeError #1034 on a rejected write.
  [Shared-domain trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)

### Acceptance

On Linux x86-64, 73 corpus entries passed with StyxRPC and 77 passed with
image codecs and without StyxRPC. The selection also passed 22 hosted checks
including AVM1 playback and native DisVM Build/Debug in both engines, seven
image tests, 21 standalone Styx tests and two StyxRPC VFS tests. The standalone
source debugger passed on Flex and Coco/R output. Two independent SWF 9
timeline traces matched in both engines. All 263 Player 9 definitions
resolved. FIR passed 94 checks. The live-cell pair passed on Unix and TCP in
both engines. The initial TCP JIT run hit the test deadline and three repeats
completed. [Corpus commands](#source-built-playback-corpus) ·
[Build/Debug commands](#native-build-and-debug-acceptance)

Three x86-64 Release timeline samples with image codecs and without StyxRPC
used 200 opens and 1,400 advances per engine per sample. Times are CPU
microseconds per operation. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 949–990 | 45–48 | 30–32 |
| JIT | 1,184–1,576 | 71–85 | 32–39 |

Open work includes cross-SWF base classes and overrides, remaining timeline,
resource and Player 9 API cases, cross-plan worker transport, full AS3 compiler
and IDE acceptance, five other architectures and physical device checks.

## Current series · v0.2205

- Native multiplexed Styx runs path lookup, open, stat, reads and fid
  cleanup on a worker. The mounted regression holds a server `Tread`
  while playback, input and another file on the same session stay
  responsive, then checks `Tflush` and fid release on root replacement.
  [Loader contract](AVM2_SWF_LOADER.md) · [Delayed-read regression](../tests/styxrpc/avm2-loader-delay.c)
- Loader decodes PNG as encoded bytes arrive and attaches the Bitmap after
  complete validation. The fixture checks progress, CRC, exact RGBA values
  and a truncated replacement. [PNG regression](../tests/avm2_tab_image.cpp)
- `stage.focus = stage` delivers focus and keyboard events to Stage.
  Reassigning it preserves focus. Tab navigation sends `FOCUS_OUT`.
  [Input and focus](AVM2_SCENES_EVENTS.md)
- Ordinary methods can use a class exported by another SWF in a shared
  `ApplicationDomain` as a parameter or result. The fixture checks class
  identity, construction, coercion and lookup after content unload.
  [Shared-domain regression](../tests/fixtures/avm2/demo/shared-loader-domain.txt)
- `Async.run` can dispatch a bound method on a transferable same-plan
  instance. The worker snapshots `this` and the arguments in one graph.
  [Task contract](ASINC_RUN.md)
- Native Debug shows source names and values for parameters, local
  `Number` and `Boolean` variables and local constants.
  [Compiler contract](../../ide/COMPILER-SERVICE.md) ·
  [Five source stops](../tests/avm2_project_locals.inc)

### Acceptance

Linux x86-64 passed 73 corpus entries with StyxRPC and 75 with image codecs
without StyxRPC. The hosted profile passed 20 further tests including AVM1
probes, mounted Loader and both native DisVM Build/Debug modes. The image
profile passed three additional tests including the native PNG and GIF
decoder regression. FIR passed 94 checks.
[Corpus commands](#source-built-playback-corpus) ·
[Build/Debug commands](#native-build-and-debug-acceptance)

The mounted Loader still uses synchronous reads on legacy serial connections.
GIF and JPEG use complete-input image decoders. Cross-SWF class fields, base
classes, catch types and overrides remain open, along with release validation
on the other five architectures and physical devices.

## Current series · v0.2204

- CTest registers the Flex playback corpus for profiles with or without
  StyxRPC. It covers timeline, input, Player 9 APIs, E4X and Loader.
  [Corpus commands](#source-built-playback-corpus)
- `Stage.tabChildren` updates navigation in the active document.
  Reads of `Stage.tabEnabled` and `Stage.tabIndex` return `false` and `-1`.
  Assignment raises error 2071. [Input contract](AVM2_SCENES_EVENTS.md)
- ABC verification tracks the joined bottom local scope for
  `getglobalscope` and rejects fixed-slot operations on a known slotless
  scope. [ABC regression](../tests/avm2_abc.cpp)
- Loader validates FWS and CWS root tag extents while bytes arrive and
  incrementally inflates CWS. Progress counts the encoded bytes read.
  [Stream contract](AVM2_SWF_LOADER.md#vfs-and-execution) · [Stream regression](../tests/avm2_loader_stream.cpp)
- `Async.run` transfers authored Object subclasses within the same ABC
  plan, retaining their fields, aliases and cycles.
  [Task contract](ASINC_RUN.md) ·
  [Paired regression](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)
- The native AS3 compiler emits source names for mutable locals held in frame
  cells in Debug. Playback stops and looks up the current values by name
  after assignments. [Compiler contract](../../ide/COMPILER-SERVICE.md) ·
  [Named-locals regression](../tests/avm2_project_locals.inc)

### Acceptance

Linux x86-64 passed 73 corpus entries with AGG/JIT and StyxRPC, and 73 with
AGG/JIT and image codecs without StyxRPC. The hosted profile also passed 19
regressions including the mounted VFS Loader, AVM1 probes and both native
Build/Debug modes. The Player 9 lookup found all 263 catalogue definitions.
Two pinned SWF 9 ENTER_FRAME fixtures matched their three-tick traces.
FIR passed 94 checks. The DisVM live-cell and authored-instance exchange
passed in both engines over Unix and TCP.
[Corpus commands](#source-built-playback-corpus) ·
[Player 9 lookup](#player-9-definition-lookup) ·
[External fixtures](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2)

Three samples of the Release image-codec profile without StyxRPC used 200
opens and 1,400 advances per engine per sample. Timings are process CPU
microseconds per operation. [Benchmark command](#timeline-benchmark-and-external-corpus)

| Engine | Open and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 985–1,285 | 53–60 | 31–38 |
| JIT | 1,253–1,527 | 78–93 | 36–42 |

The six-architecture release matrix and physical device checks remain open
for this revision. Network waits in the synchronous Styx provider can still
block the owner tick. Image decoding still runs after the final read.

## Current series · v0.2203

- AVM2 plays `DefineButton` with an empty action list and applies legacy RGB
  transforms from `DefineButtonCxform`. The interpreter and JIT check state
  pixels, masked input, SymbolClass, state replacement and collection.
  [Tag matrix](AVM2_SWF9_TAGS.md) · [Button regression](../tests/avm2_button.cpp)
- An SWF in a shared `ApplicationDomain` can assign to a mutable slot exported
  by another SWF. Both Flex builds check direct reads, reflection, a call to
  the owner's function and the retained value after unload.
  [Loader contract](AVM2_SWF_LOADER.md) · [Expected trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)

On Linux x86-64, the AGG/JIT profile with StyxRPC passed 17 selected CTest
entries, including the mounted Loader and native Build/Debug in both modes.
Both Flex variants passed the shared-domain and Loader stream checks. The
Player 9 lookup harness resolved all 263 catalogue definitions. The static
cell exchange with DisVM passed in both engines over Unix sockets and TCP,
including lease identity, task cancellation and captured class tokens.
[Build/Debug commands](#native-build-and-debug-acceptance) ·
[Player 9 lookup](#player-9-definition-lookup) ·
[Paired transport](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

## Current series · v0.2202

The two hosted Styx peers select a complete message size from their proposals
and host I/O limits. The Loader regression covers a 32 MiB client proposal
and a 16 MiB server proposal. The expected full data reply is 16,777,192 bytes.
The Loader regression passed in both engines on Linux x86-64. The native
and standalone C implementations exchanged the full data chunk in both
roles over TCP and P9MX/TCP. The standalone SDK and real DisVM also negotiated
16 MiB in both provider roles in the interpreter and JIT over Unix sockets and TCP.
[Negotiation](../../disVM/runtime/STYX-MSIZE.md) · [Loader VFS test](../tests/styxrpc/avm2-movies.c)

## v0.2201

The mounted `Loader.load` regression checks `msize` values of 256 bytes and
8 MiB alongside the 500-byte and 128 KiB cases. It compares each Styx read with
the ActionScript progress counter and checks EOF on the opened file. The
Linux x86-64 interpreter and JIT runs passed.
[Loader VFS test](../tests/styxrpc/avm2-movies.c) · [Test and byte counts](AVM2_SWF_LOADER.md#reproduce-the-playback-test)

## v0.2200

`Loader.load` reads one data reply per eligible tick on a Styx VFS stream.
The request uses the negotiated limit for the open file and the remaining
buffer. Progress reports each confirmed prefix, including a short reply.
Linux x86-64 playback passed in the interpreter and JIT with 500-byte and
128 KiB sessions.
[Loader VFS contract](AVM2_SWF_LOADER.md#vfs-and-execution) · [Styx playback test](../tests/styxrpc/avm2-movies.c)

## v0.2199

- v0.2199 introduced streamed `Loader.load` with a 16 KiB limit per owner tick.
  `LoaderInfo` and `ProgressEvent` expose the received and announced byte
  counts. Tests cover event cloning, cancellation from a progress listener,
  early EOF, reloading, GC and root replacement.
  [Provider API](FVM_SWF_SET_LIBRARY_STREAM_READER.md) · [Test](../tests/avm2_loader_stream.cpp)
- An exact public package reference can read a slot or call a function from
  a different plan in the current or a parent application domain. The test
  links the peer SWF using a compile-time SWC and confirms the same runtime
  function identity through reflection and ordinary property access.
  [Domain resolution](../src/avm2/library_domains.cpp) · [Adobe trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)
- `Async.run` copies transferable lexical fields in the same graph as the
  arguments. A read of an isolated owner-only capture fails. Assigning to a
  writable capture in the worker makes its replacement visible there.
  [Activation isolation](../src/avm2/activation_slots.cpp) · [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/StaticCellMovie.as)
- Coco/R folds 35 event constants from eight Player 9 classes into optional
  string values. Build and Debug test short names resolved via imports,
  full class names, explicit arguments and misuse diagnostics.
  [Grammar](../../fir/v1/compiler/source-grammar/as3-defaults.atg) · [Source checks](../../disVM/runtime/test_as3_project.py)

### Acceptance

The x86-64 profile passed 184 playback scenarios. The x86, ARMv7, AArch64,
RV32 and RV64 profiles without StyxRPC passed 153 playback scenarios and
20 CTest entries each under QEMU. The host profile also passed its mounted
Styx stream check, which loads a SWF larger than one chunk. The image-codec
profile passed the LoaderInfo PNG trace and the memory Loader checks at
both Flex optimization settings in both engines.

Native Build and Debug passed with both DisVM engines, including diagnostics
and stepping into linked code. FIR passed 90 checks and the AS3 frontend 10.
Adobe Flash Player matches the linked package trace and the isolated event
default trace at both Flex optimization settings.

All 12 paired cases passed over Unix and TCP in the interpreter and JIT,
including the owner-only capture check. On x86-64 with SDL2 dummy, Debug Start
and maximized SVG Test passed in both engines. The first MovieClip Test
observer expired before its first command. Both MovieClip cases passed
with the observer limit extended to 115 seconds. The font-enabled profile
passed authored text playback and selection.

Three x86-64 samples with fonts used 200 opens and 1,400 advances per engine
per sample. Mean CPU times for the interpreter ranged from 1,325–3,569 µs to
open, 63–215 µs to advance and 44–128 µs to collect. The JIT ranges were
1,641–2,990 µs, 105–198 µs and 49–101 µs. Build and port checks ran in parallel
with the samples. [Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2199

Open items include timeline reentry and input cases, nonblocking network input,
incremental decoding, writes and cross-SWF class signatures in shared domains,
class name collisions, additional Player 9 semantics and ABC checks, worker
transfer across separate ABC plans, additional AS3 declarations, and physical
graphics, audio and video acceptance.

<a id="current-series--v02198"></a>

## v0.2198

- Several SWFs can publish distinct definitions in one explicit
  `ApplicationDomain`. Both reflection APIs see the shared plans, and the
  domain keeps the definitions after the first Loader unloads.
  [Domain binding](../src/avm2/library_domains.cpp) · [Shared domain fixture](../tests/fixtures/avm2/demo/SharedLoaderDomainMovie.as)
- `LoaderInfo` exposes original width and height as well as SWF frame rate,
  file version and ActionScript version. The SWF-specific fields raise #2098
  for an image and metadata that is still unavailable raises #2099.
  [Metadata contract](AVM2_SWF_LOADER.md#intrinsic-content-metadata)
- `new EventDispatcher(target)` retains a native `IEventDispatcher` and uses
  its ancestors for propagation. Local listeners see the supplied target.
  Redispatch clones the event and keeps the original cancellation state.
  [Dispatch contract](AVM2_SCENES_EVENTS.md#stage-and-delivery) · [Adobe trace](../tests/fixtures/avm2/demo/dispatcher-target.txt)
- The verifier takes a declared type from a linked script variable for
  `getlex`, including a valid read and rejection of an absent fixed slot.
  [Verifier](../src/avm2/verify_named_values.inc) · [ABC fixture](../tests/avm2_statics.cpp)
- Explicit worker arguments, activation captures and values inside an Array
  now share the same graph codec for Class identity.
  [Worker packet](../src/avm2/worker.cpp) · [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/StaticCellMovie.as)
- Build and Debug encode all eight built-in `Math` constants, including a
  folded `Math.PI + Math.E`, in optional signatures.
  [Source lowering](../../fir/v1/compiler/lower_project_parameters.inc) · [Project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance

The x86-64 profile passes 182 playback scenarios, including both Player 9
catalogue movies. The x86, ARMv7, AArch64, RV32 and RV64 profiles without
StyxRPC each pass 151 playback scenarios and 20 CTest entries under QEMU.
The codec-free profiles use the trace that includes the expected PNG load
failure. The first run used the image-codec trace. Both variants of the
fixture pass when rerun with the reference for their build profile. The
x86-64 image-codec profile matches the complete Adobe PNG trace and passes
the memory Loader lifecycle checks in both engines.

Build and Debug produce matching exports, diagnostics and source stops in
both DisVM engines. The FIR suite passes 90 checks, with one timing-sensitive
case passing on retry, and the AS3 frontend suite passes all 10 checks.

All 12 paired cases pass over Unix sockets and TCP in both engines,
including the compiled project, the Flex worker and mixed RPC. The x86-64
SDL2 dummy profile passes Debug Start from the right shelf in both engines.
It also passes both AS2 shelf Test scenarios with a maximized SVG editor,
for a scene frame and a MovieClip, in both engines. The Test observer uses
the 65-second limit. Adobe reproduces the shared domain, LoaderInfo metadata
and event-delegation traces at both Flex optimization settings. The
font-enabled profile passes the authored text and text selection checks.

Three x86-64 samples with fonts cover 200 opens and 1,400 advances per engine
per sample. Mean CPU times for the interpreter range from 1,358–5,719 µs to
open, 75–407 µs to advance and 39–190 µs to collect. The JIT ranges are
1,500–4,977 µs, 79–363 µs and 39–147 µs. Build and port checks ran in parallel
with the samples.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2198

The stages still track additional timeline reentry and input, incremental
loading, static linking and colliding classes between SWFs in a shared domain,
remaining Player 9 semantics and ABC checks, worker transfer between separate
ABC plans, additional AS3 declarations, and physical graphics, audio and video
acceptance.

<a id="current-series--v02197"></a>

## v0.2197

- A removal listener can seek to another frame before an outer SWF 9
  `enterFrame` seek returns. The listener observes its own destination.
  The outer seek then publishes its destination and runs that frame script.
  [Frame construction](../src/avm2/frame_construction.cpp) · [Adobe trace](../tests/fixtures/avm2/demo/removal-reentry.txt)
- `Loader.load` and `Loader.loadBytes` capture an explicit, unused
  `LoaderContext.applicationDomain` when they queue a SWF. Binding happens
  before first-frame initialization. Two loaders can import the same ABC
  into independent domains, with distinct definitions and a shared parent.
  [Loader contract](AVM2_SWF_LOADER.md#explicit-application-domain) · [Adobe trace](../tests/fixtures/avm2/demo/loader-domain.txt)
- `Object.prototype.isPrototypeOf` follows actual prototype links and the verified
  authored class chain. The check covers Object, Array, nested authored
  classes, primitive candidates and calls with a supplied receiver.
  [API reference](AVM2_IS_PROTOTYPE_OF.md) · [Adobe trace](../tests/fixtures/avm2/demo/prototype-membership.txt)
- Worker input and output graphs now carry authored and built-in Class
  tokens. Repeated references resolve to the same token in the receiving
  heap. Lazy result classes initialize on the owner while the task is
  pending.
  [Graph restoration](../src/avm2/worker_array_graph.cpp) · [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/WorkerGraphResultType.as)
- Coco/R folds numeric optional defaults with parentheses, addition,
  subtraction, multiplication, division and remainder. The final type
  check covers integer bounds, while Number can represent infinity and NaN.
  [Grammar](../../fir/v1/compiler/source-grammar/as3-defaults.atg) · [Native project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance

Four fixtures match Adobe projector traces at both Flex optimization settings.
Build and Debug produce matching results for optional arithmetic and report the
invalid operand at its source line in both DisVM engines. The FIR and AS3
frontend suites pass 90 and 10 tests respectively.

The x86-64 profile passes 176 matrix scenarios, including both Player 9
catalogue movies. Its selected CTest suite passes 60 entries. The 11 CTest
entries needing a movie argument run in the playback matrix or separately.
The x86, ARMv7, AArch64, RV32 and RV64 QEMU profiles without StyxRPC each
pass 145 matrix scenarios and 20 CTest entries.

The Flex worker, native Build worker and mixed RPC pass in both engines
over Unix sockets and TCP, for 12 paired runs. The first JIT TCP attempt
for the Flex worker exceeded its deadline during the concurrent checks
and passed on retry. The SDL2 dummy profile passes the right-shelf Debug
Start scenario in both engines and the authored text and selection checks.
The maximized SVG shelf Test also passes in both engines for AS2 on a
scene frame and in a MovieClip. Two sequential runs timed out before
the observer sent a chrome command. The scene passed with the 65-second
observer limit and the MovieClip passed in isolated 115-second runs.

With fonts enabled, three x86-64 samples cover 200 opens and 1,400 advances
per engine per sample. Mean CPU times for the interpreter range from
1,832–3,432 µs to open, 150–174 µs to advance and 56–122 µs to collect.
The JIT ranges are 3,042–4,984 µs, 206–264 µs and 87–131 µs respectively.
Port checks were running concurrently.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2197

The stages retain further timeline reentry and input cases, incremental
Loader progress, multiple ABC plans in one domain, other Player 9 APIs and
ABC verification, Class transfer between unrelated launch domains, and
more AS3 declarations and compile-time expressions. Physical graphics,
audio and video device checks remain open.

<a id="current-series--v02196"></a>

## v0.2196

- An authored child becomes visible in its public slot after its `added`
  and `addedToStage` listeners and before `frameConstructed`. During the
  removal events, the child has left the display list. Its parent, root,
  Stage and slot still resolve. The slot clears before the next broadcast or
  before an explicit `gotoAndStop` returns from `enterFrame`.
  [Lifecycle code](../src/avm2/timeline_events.cpp) · [Adobe trace](../tests/fixtures/avm2/demo/named-placement-trace.txt)
- `getlex` carries the class identity of a linked definition when the
  method has no competing lexical scope. The verifier can reject an
  absent slot on a constructed instance at load time.
  [Verifier](../src/avm2/verify_named_values.inc) · [ABC fixture](../tests/avm2_statics.cpp)
- A worker can return an authored or built-in `Class` directly. The owner
  resolves the class in its original domain. A lazy initializer that polls
  the task observes the pending result until restoration finishes.
  [Restoration](../src/avm2/worker_classes.cpp) · [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/WorkerResultType.as)
- Build and Debug encode numeric constants from `int`, `uint` and `Number`
  in optional signatures. The checks cover integer extrema, both infinities,
  NaN, the smallest positive `Number`, explicit arguments and source diagnostics.
  [Coco/R production](../../fir/v1/compiler/source-grammar/as3-project.atg) · [Project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Acceptance

Both Flex optimization settings reproduce the four-tick Adobe lifecycle
trace. Build and Debug pass from both DisVM engines, including source
stepping and diagnostics for an unknown constant or infinity in an integer
parameter. The FIR and AS3 frontend suites pass 90 and 10 tests.

The x86-64 profile passes 168 matrix scenarios and two Player 9 definition
movies. Its selected CTest suite passes 60 entries. The 11 entries needing
movie arguments run separately. The x86, ARMv7, AArch64, RV32 and RV64 QEMU
profiles each pass 137 matrix scenarios, two Player 9 definition movies
and 20 CTest entries. The QEMU profiles use the configuration without StyxRPC.

The Flex worker, native Build worker and mixed RPC pass in both engines
over Unix sockets and TCP. Two first attempts exceeded their respective
deadlines on the concurrent host and passed on retry.

With SDL2 dummy, the right-shelf Debug Start test passes in both engines
with the standard deadline on retry. The maximized SVG Test passes with
AS2 on a scene frame and in a MovieClip in both engines, with a 65-second
observer limit. The chained debugger suite passes Stage in the interpreter.
Its nested MovieClip case stopped before opening the debugger panes in one
run and after accepting a source breakpoint in another.

Three x86-64 samples with fonts each measure 200 opens and 1,400 advances
per engine. Mean interpreter CPU times are 1,270–1,492 µs to open and begin
playback, 68–84 µs to advance and 45–47 µs to collect. The JIT ranges are
1,517–1,796 µs, 93–113 µs and 40–43 µs. The port jobs were running during
these measurements.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2196

The seven stages track additional lifecycle cases, asset and Loader
behavior, untyped ABC calls and remaining Player 9 APIs, transfers across
independent ABC domains, and more AS3 declarations and compile-time
expressions. Physical graphics, audio and video device checks remain open.

<a id="current-series--v02195"></a>

## v0.2195

- An explicit SWF 9 seek from `enterFrame` updates the native child list
  during the handler. Superseded placements disappear without running
  their constructors or firing removal events. The regression also
  covers a stopped root resuming on the target frame and a child holding
  its initial frame after it is constructed by a seek.
  [Frame reentry](../src/avm2/frame_reentry.cpp) · [Adobe trace](../tests/fixtures/avm2/demo/seek-placement.txt)
- The verifier follows the results of a qualified getter, field read or
  method call on a known class token or a supported final instance layout.
  The slot test checks that a missing slot is rejected when loading ABC.
  Player 9 reflection methods also work through computed public keys on
  Object, Array and their tested authored subclasses.
  [ABC test](../tests/avm2_statics.cpp) · [Property trace](../tests/fixtures/avm2/demo/property-enumeration.txt)
- Coco/R emits the package namespace for static `internal` references
  from package functions as well as classes. The linked project exercises
  a field, setter and typed call from `transfer`.
  [Static lowering](../../fir/v1/compiler/abc_static.inc) · [Package function](../tests/fixtures/avm2/project/Transfer.as3)
- An allocation failure while restoring an asynchronous Array result
  becomes a task status. The owner leaves result restoration and restores
  its prior AVM2 execution flag even if lazy initialization runs out of memory.
  [Array restoration](../src/avm2/worker_array_graph.cpp) · [Task result](../src/standard/async_task_result.inc)

### Acceptance

The [timeline fixtures](../tests/fixtures/avm2/README.md#building-the-timeline-tests)
compare the explicit seek and computed reflection traces against Adobe
with both Flex optimization settings.

The x86-64 profile passed 166 scenarios. Of the 71 selected host CTest
entries, 60 passed and 11 require movie arguments. Separate runs exercised
those 11 entry points. FIR passed 90 CTest entries and the AS3 frontend 10.
The x86, ARMv7, AArch64, RV32 and RV64 profiles each passed 135 scenarios
and 20 CTest entries under QEMU. The charset scenario timed out at 60
seconds on x86, ARMv7 and AArch64 in the concurrent matrix. Separate runs
passed on those ports with a 180-second limit per Flex variant, the same
limit used for RISC-V.
Build and Debug passed with source stepping and source diagnostics in both
DisVM modes. The project remained compatible with the inherited and
combined SWC playback fixtures.

The Flex worker, native worker and mixed RPC each passed in both engines
over Unix sockets and TCP. The first TCP interpreter run of the Flex
worker hit the 15-second test deadline and completed on retry.

With SDL2 dummy, shelf Debug Start passed with its standard deadline on
retry after the port matrix. Test from a maximized SVG passed for both
script locations in both engines with a 65-second observer limit. The
full Stage and MovieClip debugger check passed after retry in both engines
with a 115-second observer limit and a 145-second paired deadline.

Three x86-64 samples with fonts measured 200 opens and 1,400 advances
per engine after the other suites finished. Mean CPU times for the
interpreter ranged from 1,142 to 1,545 µs for open and first frame, 49 to
83 µs for advance and 32 to 61 µs for collection. The JIT ranges were
1,131 to 2,084 µs, 68 to 130 µs and 34 to 61 µs in the same order.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2195

Remaining SWF 9 work includes additional lifecycle and named-instance
cases, untyped call and property results, additional AS3 declarations and
Player 9 members. Transfer across independently loaded ABC domains and
physical device checks remain open. Later SWF display modes have their
own compatibility work.

<a id="current-series--v02194"></a>

## v0.2194

- The native list is projected before the SWF 9 `enterFrame` broadcast.
  A pending authored placement counts toward `numChildren`. Lookup by
  index and name yields `null` until construction. `removeChildAt` yields
  `null` and leaves the pending placement in the timeline.
  [Frame construction](../src/avm2/frame_construction.cpp) ·
  [Adobe trace](../tests/fixtures/avm2/demo/wrap-playback.txt)
- The verifier propagates `callstatic` return types and layouts of class
  tokens through `newclass`, `construct` and `convert_o`. It rejects an
  absent slot at load when the receiver layout is known. The Player 9
  trace covers Object property flags, declared fields, dynamic names and
  Array indexes in both optimization settings.
  [Verifier test](../tests/avm2_statics.cpp) ·
  [Object property operations](../src/avm2/object_properties.cpp)
- The owner resolves a lazy class before attaching any fields from the
  worker result. The copied instance keeps its indexed entries, declared
  fields and cycles without replaying its constructor. Polling during the
  class initializer still observes a pending result.
  [Worker graph](../src/avm2/worker_array_graph.cpp) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/LazyWorkerArray.as)
- Coco/R uses the declared package namespace when reading or writing a
  static `internal` trait through another class. Build and Debug cover
  field assignment, paired accessors, optional arguments and a method
  reference. Cross-package access produces a source diagnostic.
  [Static lowering](../../fir/v1/compiler/abc_static.inc) ·
  [Project fixture](../tests/fixtures/avm2/project/Payload.as3)

### Acceptance

The [graphics fixtures](../tests/fixtures/avm2/README.md#building-the-timeline-tests)
compare the native placement and public property traces with Adobe using
both Flex optimization settings.

The x86-64 profile passed 164 scenarios. The x86, ARMv7, AArch64, RV32 and
RV64 profiles each passed 133 scenarios and 20 CTest entries under QEMU.
The RISC-V charset runs used a 180-second deadline per Flex variant.
On the host, 44 AVM2 and StyxRPC CTest entries and 16 Array, graph and
worker entries passed. Separate runs exercised the 11 host CTest entry
points that take movie arguments. FIR passed 90 CTest entries, the AS3
frontend 10 and SWL 7. Both engines resolved all 263 catalogue definitions.

Twelve paired runs passed for the Flex worker, the native worker and
mixed RPC across Unix sockets and TCP in both engines. In the first Unix
interpreter run with the Flex worker, one transport closed before the
last acknowledgement. The repeat completed the exchange.

Build and Debug passed with source stepping and visibility diagnostics in
both DisVM modes, including the inheritance and SWC exports. With SDL2
dummy, shelf Debug Start passed in both engines. Maximized SVG Test
passed for scripts on Stage and on a MovieClip in both engines after
increasing the observer limit from 18 to 65 seconds. The full debugger
check passed for both scopes and engines on retry with a 115-second
observer limit and a 145-second paired deadline. The first run reached
the observer limit while preparing the movie.

Each of three text-enabled x86-64 samples measured 200 opens and 1,400
advances per engine. The interpreter sample means ranged from 1,379 to
1,438 µs CPU for open and first frame, 70 to 79 µs for advance, and 42 to
50 µs for collection. The JIT ranges were 1,705 to 2,536 µs, 111 to 166 µs,
and 51 to 75 µs in the same order.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2194

Open timeline cases include lifecycle ordering when a listener replaces a
pending frame and display modes from later SWF versions. The ABC verifier
still needs complete tracking of dynamic call and property results. Additional
AS3 declaration forms, Player 9 member coverage, transfer across independently
loaded ABC domains and physical device checks remain open.

<a id="current-series--v02193"></a>

## v0.2193

- `enterFrame`, `frameConstructed` and `exitFrame` each use their own
  registration order. Stage, onstage and offstage objects share the same
  broadcast. When a timeline wraps naturally, departing clips finish their
  selected frame and can run its script before the root frame script.
  [Subscriptions](../src/avm2/frame_subscriptions.cpp) ·
  [Natural wrap](../src/avm2/frame_wrap.cpp)
- The sealed Array trace covers length-only construction, numeric and
  string property keys, inherited operations and reflection. The ABC
  verifier tracks authored instance layouts for typed parameters, coercion,
  slots and catch values. A typed call fixture checks a valid public slot
  read and rejects an absent slot at load.
  [Array trace](../tests/fixtures/avm2/demo/array-mutations.txt) ·
  [Verifier fixture](../tests/avm2_statics.cpp)
- `Async.run` restores locally linked Array subclasses in both directions.
  The returned graph retains declared fields, aliases, cycles and live
  references. The launch domain supplies the class when restoring a result.
  [Result packet](../src/capi/worker_values.cpp) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/StaticCellMovie.as)
- Coco/R emits `internal` and implicit package visibility for instance
  members and supports 23 inherited Array calls. Methods with return values
  can be used in expressions. Build and Debug use the result of `push` and
  call an inherited internal method with optional arguments in the same package.
  [Member signatures](../../fir/v1/include/fir_abc_display.h) ·
  [Array project fixture](../tests/fixtures/avm2/project/Payload.as3) ·
  [Inheritance fixture](../tests/fixtures/avm2/project/OptionalBase.as3)

### Acceptance

The [graphics fixtures](../tests/fixtures/avm2/README.md#building-the-timeline-tests)
reproduce the broadcast, natural wrap and Array traces in both engines,
using both Flex optimization settings. The matrix also compares three
instrumented timelines derived from the external corpus over four ticks.

The x86-64 profile passed 162 scenarios. The x86, ARMv7, AArch64, RV32 and
RV64 profiles each passed 131 scenarios and 20 CTest entries under QEMU.
The RISC-V charset runs used a 180-second deadline per Flex variant. On the
host, 44 AVM2 and StyxRPC CTest entries and 16 Array, graph and worker
entries passed. The host checks also exercised the 11 CTest entry points
that require movie arguments. FIR passed 90 CTest entries, the AS3 frontend
10 and SWL 7. Both engines resolved all 263 catalogue definitions.

Twelve paired runs covered Unix sockets and TCP in both engines for the
Flex worker and live-cell graph, the native worker graph and mixed RPC.
Build and Debug passed with source stepping in both DisVM modes, including
the inheritance and SWC exports. With SDL2 dummy, shelf Debug Start passed
in both engines and maximized SVG Test passed for frame and MovieClip
scripts in both engines. The full Stage and MovieClip debugger check
passed in both engines on retry with a 115-second observer limit and a
145-second paired deadline. The default observer limit first expired in
the nested interpreter scenario.

The text-enabled x86-64 profile measured 200 opens and 1,400 advances per
engine. Mean CPU times for opening and running the first frame, advancing
and collecting were 1,799, 98 and 64 µs in the interpreter and 2,080,
102 and 47 µs in JIT.
[Benchmark command and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2193

Forward placements still need the native display list to be visible during
`enterFrame` before the new child's constructor. The remaining language work
includes full verifier type tracking, more AS3 declaration forms and
individual Player 9 member behavior. Worker graphs across independently
loaded ABC domains and physical device checks remain open.

<a id="current-series--v02192"></a>

## v0.2192

- AVM2 selects the next playing frame before the `enterFrame` broadcast.
  Listeners see the selected frame and its labels while the display list
  still follows the construction schedule. An explicit seek replaces the
  planned frame. A stop or play during the broadcast controls the next
  natural tick. [Playhead selection](../src/avm2/frame_playhead.cpp) ·
  [Adobe trace](../tests/fixtures/avm2/demo/playhead.txt)
- The verifier uses the declared receiver layout for named class methods.
  The static method fixture rejects a read of an absent slot during load.
  Sealed Array `join`, `toString`, `indexOf` and `forEach` use public numeric
  slot access. The Adobe trace covers packed and empty subclasses.
  [Verifier test](../tests/avm2_statics.cpp) ·
  [Sealed Array trace](../tests/fixtures/avm2/demo/sealed-array.txt)
- `Async.run` restores Array subclasses known to the worker ABC domain.
  Declared fields, indexed slots, named properties and live cell references
  join the same graph. The worker attaches its own class objects and
  preserves aliases and cycles. [Worker restore](../src/avm2/worker_array_graph.cpp) ·
  [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/WorkerArray.as)
- Coco/R supports inherited `this.length` reads and writes plus Array
  calls to `push`, `pop`, `shift`, `unshift`, `reverse`, `splice`, `sort`,
  `sortOn` and `forEach` as statements in a direct Array subclass. Build and
  Debug compile the same authored source.
  [Native member signatures](../../fir/v1/include/fir_abc_display.h) ·
  [Project fixture](../tests/fixtures/avm2/project/Payload.as3)

### Acceptance

The x86-64 profile passed 153 scenarios. The x86, ARMv7, AArch64, RV32
and RV64 profiles each passed 122 scenarios and 20 CTest entries under
QEMU. The host passed 44 selected AVM2 and StyxRPC CTest entries, plus
16 separate entry points for workers, serialisation, graph transfer and
legacy Array methods. Eleven host entries require fixture arguments.
FIR passed 90 CTest entries, the AS3 frontend 10 and SWL 7. Both engines
resolved all 263 Player 9 catalogue definitions. The charset scenario
reached the 60-second deadline under QEMU on both RISC-V profiles in
the concurrent run. The RV64 retry passed at the original deadline.
The RV32 retry passed with 180 seconds per Flex variant.

Twelve paired runs exercised static worker snapshots and live cells,
native worker graphs and mixed RPC through Unix sockets and TCP in
both execution modes. Native Build and Debug passed with source stepping
in both DisVM modes. SDL2 dummy passed shelf Debug Start and all four
maximized SVG Test cases with a frame or placed MovieClip script.
The full Stage and MovieClip debugger check passed in both engines with
a 115-second observer limit and a 145-second paired deadline on retry. It reached the default
observer limit during startup or after Continue in the earlier runs.

The text-enabled x86-64 profile measured 200 opens and 1,400 advances
per engine. Mean CPU times for opening and running the first frame,
advancing and collecting were 1,813, 122 and 59 µs in the interpreter
and 2,637, 176 and 88 µs in JIT.
[Benchmark and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2192

Instrumented nested reentry movies match through the first two ticks.
Later broadcasts still differ in sibling order, and a natural wrap
differs in which child receives a frame script. Other open cases include
length-only construction and mutation of sealed Arrays and full verifier
type tracking.
Player 9 still needs behavior coverage for individual members. Array
subclasses returned from the worker or sent between domains, additional
AS3 declaration forms, independent movies and physical device checks
remain open.

<a id="current-series--v02191"></a>

## v0.2191

- A nested SWF 9 seek from `frameConstructed` keeps the selected subtree
  on its constructed frame for one tick. A newly placed clip can run its
  first-frame script in the normal queue and again in the late registration
  queue. An address repeated by the handler holds the subtree again.
  [Frame reentry](../src/avm2/frame_reentry.cpp)
- Authored Array subclasses retain native elements and a separately traced
  table of declared fields. Dynamic subclasses preserve holes, inherited
  indices, named properties and class identity. The full 58-line
  `BitmapData.paletteMap` coercion case agrees with the Adobe projector at
  both Flex optimization settings. The Array inheritance fixture covers
  a two-level constructor chain and collection between ticks.
  [Array implementation](../src/avm2/array_instance.cpp) ·
  [Palette fixture](https://github.com/ruffle-rs/ruffle/tree/02ba23c/tests/tests/swfs/avm2/bitmapdata_palettemap_coercion) ·
  [Array fixture](../tests/fixtures/avm2/demo/ArrayInheritanceMovie.as)
- Coco/R emits dynamic class traits and native Array superclass calls.
  The native Build and Debug fixture uses a dynamic Array subclass through
  its interface and Array types. It checks indexed access, inherited methods
  and source stops in the same project.
  [Source grammar](../../fir/v1/compiler/source-grammar/as3-project.atg) ·
  [Project fixture](../tests/fixtures/avm2/project/Payload.as3)

### Acceptance

The x86-64 profile passed 149 scenarios. The x86, ARMv7, AArch64, RV32
and RV64 profiles each passed 118 scenarios under QEMU and 20 CTest
entries. The scenario matrix includes 14 external timeline movies,
23 external XML inputs and three external palette tests in both Flex
variants. All 263 Player 9 catalogue definitions resolved. The host
passed 44 CTest entries, with 11 additional entries requiring fixture
arguments. FIR passed 90 CTest entries, the AS3 frontend 10 and SWL 7.

Twelve paired runs exercised live cells, shared ordinary class graphs and
mixed RPC through Unix sockets and TCP in the interpreter and JIT.
Native Build and Debug passed with source stepping in both DisVM modes.
The SDL2 dummy profile passed Stage and MovieClip debugging, shelf Debug
Start and the maximized SVG Test for both a frame and a placed symbol.
One parallel GUI run reached its deadline before it sent the maximize
command. The four isolated maximized cases passed on the repeat.

The text-enabled x86-64 profile measured 200 opens and 1,400 advances per
engine. Mean CPU times for opening with the first frame, advancing and
collecting were 1,507, 90 and 51 µs in the interpreter and 1,958, 147 and
53 µs in JIT.
[Desktop coverage](#native-build-and-debug-acceptance) ·
[Benchmark and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2191

Other timeline orderings still need reference coverage, including when
`currentFrame` changes relative to `enterFrame`. The roadmap also tracks
sealed Array method behavior, complete ABC type tracking, uncovered Player 9
members, transfer of Array subclasses, additional AS3 declaration forms,
independent movies and physical device checks.

<a id="current-series--v02190"></a>

## v0.2190

- During ordinary SWF 9 timeline playback, the VM retains native projections
  for construction in display order. A handler can request a seek during
  placement. The VM finishes the ordinary placements, projects the seek
  targets in request order and runs frame scripts in display order.
  [Construction queue](../src/avm2/frame_construction.cpp)
- AS3 `BitmapData.paletteMap` converts palette entries in channel order,
  keeps inherited values at holes within the original length and writes a
  clipped snapshot with Flash alpha rounding. `Number`, `int` and `uint`
  expose `toString(radix)` and `valueOf()`. An out-of-range radix raises
  RangeError #1003. [Palette API](AVM2_BITMAP_TIMER.md#palette-mapping) ·
  [Numeric implementation](../src/avm2/number_members.cpp) ·
  [Native Array prototype](../src/avm2/native_prototypes.cpp)
- Coco/R emits ABC `NEED_REST` for the final `...name` parameter in a
  package function, method, constructor or interface. The arguments beyond
  the fixed parameters are available as a fresh Array, including when the
  caller passed no extra values. Debug retains source stops in rest-enabled
  movies. Build checks mismatched override and interface signatures.
  [Project signature tests](../../disVM/runtime/test_as3_project.py)

### Acceptance

The x86-64 profile passed 143 scenarios in both engines. The x86, ARMv7,
AArch64, RV32 and RV64 profiles each passed 112 under QEMU and passed 20
CTest entries. The scenario matrix includes 13 exact external timeline
traces, 23 external XML inputs and two external palette tests in both
Flex variants. All 263 Player 9 catalogue definitions resolved. The host
passed 44 CTest entries with 11 additional entries requiring fixture
arguments. FIR passed 90 CTests, the AS3 frontend 10 and SWL 7.

Twelve paired runs exercised live cells, shared ordinary class graphs and
mixed RPC through Unix sockets and TCP in both engines. On x86-64 with
SDL2 dummy video, Stage and MovieClip debugging, shelf Debug Start and
maximized SVG Test passed in both DisVM modes. The font-enabled benchmark
ran 200 opens and 1,400 advances per engine. Average CPU times in µs for
open with first frame, advance and collection were 1,001, 49 and 31 in
the interpreter and 1,185, 86 and 32 in JIT.
[Benchmark and corpus](#timeline-benchmark-and-external-corpus)

### Remaining work in v0.2190

The `swf_9_goto_in_construct_frame` trace still differs in repeat entry and
the next frame of a descendant. The full external palette coercion movie
also requires an authored subclass of Array. Additional source declaration
forms, verifier type tracking, Player 9 members, independent movies and
physical device coverage remain open.

<a id="current-series--v02189"></a>

## v0.2189

- Build and Debug resolve unopened dependencies from the entry's source
  root in the active Dis namespace. An editor snapshot takes precedence over
  a file with the same declaration. The regression builds a chain through a
  mounted archive, falls back from `.as3` to `.as` for one package function,
  and checks that Debug preserves the exact source paths and bytes.
- A binary SWC class can extend a class built from this project's source.
  Build and Debug check a protected field and a virtual call across the
  source–binary–source chain. A cycle through the binary class is rejected
  at its source edge. Coco/R reads `final` methods and accessors, which carry
  the final trait in ABC and reject derived overrides.
- A workspace close waits for the confirmation from a single dirty MovieClip
  source window. The debugger regression now explicitly discards its private
  dirty buffer after checking Apply and Cancel, then waits for shutdown.
  The debugger fixture allows 55 seconds for the complete UI sequence.

[Source lookup](../../ide/compileproject.md) ·
[Inheritance tests](../../ide/dis/examples/as3-inheritance/README.md) ·
[Debugger fixture](../../ide/tests/check_movie_debugger.py) ·
[Draft close regression](../../ide/tests/check_clip_close.py)

### Acceptance

Both FlashVM engines passed 136 scenarios on x86-64. The x86, ARMv7,
AArch64, RV32 and RV64 profiles under QEMU each passed 105. The matrix
includes the native exports from both DisVM engines, 12 exact external
timeline traces and 23 external XML inputs in both Flex variants. All
263 catalogue definitions resolved. The host passed 42 AVM2 and StyxRPC
CTests. Eleven entries requiring fixture arguments were skipped in that
invocation. FIR passed 90 CTests, the AS3 frontend 10 and SWL 7. Twelve
paired DisVM runs covered native and Flex live cells and mixed RPC over
Unix and TCP.

With SDL2 dummy video, the full movie debugger scenario passed on Stage
and on an authored MovieClip in both DisVM modes. The dirty MovieClip
close regression and four maximized SVG Test cases passed. Both shelf Debug Start runs preserved the paused session through scene tab and camera changes.

The font-enabled x86-64 [timeline sample](#timeline-benchmark-and-external-corpus)
used 200 opens and 1,400 advances per engine. Average CPU times in µs for
load and first frame, advance and collection were 1,403, 83 and 43 in the
interpreter and 1,376, 85 and 35 in JIT.

### Remaining work in v0.2189

The independent `swf_9_goto_in_added_handler_order` trace still differs in
constructor order. The `swf_9_goto_in_construct_frame` trace differs in
reentry and the descendant's next frame. Generic signatures and additional
declaration forms remain open. The compatibility matrix also tracks
uncovered Player 9 members, independent movies and physical devices.

<a id="current-series--v02188"></a>

## v0.2188

- A lifecycle callback raised by late placement can queue another frame
  seek. The VM projects the target and runs its script before `exitFrame`
  within the same tick. The two-frame fixture covers placement and the
  three-frame variant redirects the parent from the child's `ADDED` handler.
- TextField keeps a nonempty selection visible in gray after focus moves
  when `alwaysShowSelection` is enabled. The font-enabled test compares the
  selection trace and checks the rendered highlight.
- Native Build and Debug preserve protected instance namespaces in ABC,
  resolve inherited fields and methods, and check overrides against the
  corresponding declaration. The fixture writes a field from a binary base
  and checks dispatch into the source override through both sides of the
  chain. Build rejects a visibility mismatch and a protected getter offered
  as a public interface implementation.

[Timeline fixture](../tests/fixtures/avm2/demo/LateSeekMovie.as) ·
[Text and focus](AVM2_TEXT_REFLECTION.md) ·
[SWC metadata](../../linker/swl_swc_class.md) ·
[Native inheritance example](../../ide/dis/examples/as3-inheritance/README.md)

### Acceptance

Both FlashVM engines passed 130 scenarios on x86-64. The x86, ARMv7,
AArch64, RV32 and RV64 profiles under QEMU each passed 99 scenarios and
20 CTests. The charset check timed out in the parallel RV32 and RV64
runs and passed on a serial rerun in both Flex variants. The matrix
includes 12 exact external timeline traces, 23 external XML inputs in
both Flex optimization modes and the two late-seek fixtures. All 263
Player 9 definitions resolved.

The host selection passed 42 AVM2 and StyxRPC CTests. Eleven entries
requiring explicit fixture arguments were skipped in that invocation.
Native and Flex live cells and mixed RPC passed 12 paired DisVM runs over
Unix and TCP. FIR passed 90 CTests, the AS3 frontend 10 and SWL 7. The
font-enabled profile passed the text metrics, selection and raster checks
in both engines and both Flex variants.

With SDL2 dummy video, the four maximized SVG Test runs and two shelf
Debug Start sessions passed. Run Test rotated the accepted MovieClip in
both DisVM modes. The draft restart and bad-source checks passed in both
modes on a rerun with a 55-second fixture deadline. The full movie debugger
scenario stalled before its second mapped breakpoint on the interpreter
run and timed out on repeat.

The x86-64 font-enabled [timeline sample](#timeline-benchmark-and-external-corpus)
used 200 opens and 1,400 advances per engine. Average CPU times in µs for
load and first frame, advance and collection were 1,046, 40 and 29 in the
interpreter and 1,060, 62 and 28 in JIT.

### Remaining work in v0.2188

The external `swf_9_goto_in_added_handler_order` trace still differs in
constructor order. The `swf_9_goto_in_construct_frame` trace differs in
reentry and the descendant's next frame. The compiler still needs binary
chains through source bases, source dependency discovery, additional
declaration forms and generic signatures. Wider Player 9 member behavior
and independent movie and device coverage remain open.

<a id="current-series--v02187"></a>

## v0.2187

- Seeks requested during construction are finalized before
  `frameConstructed`. When they add frame scripts, the queue follows display
  traversal order. A same-frame `gotoAndStop` or `gotoAndPlay` during that
  event changes playback without scheduling an already entered frame again.
- `TextField.replaceSelectedText` shares the native editing path, treats
  replacement text literally and collapses the selection. The fixture edits
  a range that spans a surrogate pair and checks insertion and deletion
  during focus changes. [Text and focus](AVM2_TEXT_REFLECTION.md)
- `isXMLName` uses the local part of a supplied QName, including QNames in
  a specific or wildcard namespace. The name still has to be a valid
  non-wildcard local name. [E4X behavior](AVM2_XML.md)
- A worker reconstructs a class object captured as a `with` target in its
  own domain. The regression checks that both the scope and ordinary
  captures refer to the same worker-local Array class.
- Native Build and Debug verify public binary interface signatures, including
  inherited accessors and optional parameters, from two linked archives.
  The debug source index stays attached to the authored class. The fixture
  calls both interface levels and verifies early source diagnostics for
  missing ancestors and unimplemented members.

[Late seek fixture](../tests/fixtures/avm2/demo/LateSeekMovie.as) ·
[Worker fixture](../tests/avm2_worker_fixture.hpp) ·
[SWC metadata](../../linker/swl_swc_class.md) ·
[Native inheritance example](../../ide/dis/examples/as3-inheritance/README.md)

### Acceptance

On x86-64, 128 scenarios passed in both FlashVM engines. Linux x86, ARMv7,
AArch64, RV32 and RV64 under QEMU each passed 97 scenarios and 20 CTests.
The matrix covers 12 exact external timeline traces, 23 external XML inputs
in both Flex optimization modes and native Build and Debug with binary
interface dispatch. All 263 Player 9 catalogue definitions resolved.

On the host, the AVM2 and StyxRPC CTest selection passed 42 checks and listed
11 entries requiring explicit fixture arguments as skipped. Twelve paired
runs with DisVM passed through Unix and TCP in both DisVM modes. The x86-64
font-enabled build passed the replacement and caret traces in both engines
and both Flex variants. With SDL2 dummy video, the four maximized SVG Test
runs and two shelf Debug Start runs passed. Seven standalone SWL tests passed.

The x86-64 font-enabled [timeline sample](#timeline-benchmark-and-external-corpus)
used 200 opens and 1,400 advances per engine. Average CPU times in µs for
load/first frame, advance and collection were 911, 44 and 28 in the interpreter
and 1,065, 61 and 27 in JIT.

### Remaining work in v0.2187

In `swf_9_goto_in_added_handler_order`, the frame-script and
`frameConstructed` order now matches. The relative order of new constructors
still differs. In `swf_9_goto_in_construct_frame`, the spurious second parent
script is gone. Reentry and the descendant's next frame still differ from the
reference. SWC inheritance still needs protected traits and binary chains
through authored source bases. Other open compiler work includes dependency
source discovery, declaration forms and generic signatures. Wider Player 9
member behavior and device and independent movie coverage remain open.

<a id="current-series--v02186"></a>

## v0.2186

- SWF 9 closures with wildcard parameter and result types and no defaults
  accept missing and surplus arguments. Zero-parameter closures accept
  surplus arguments with any result type. Other signatures retain their
  argument checks. The two additional external `enterFrame` films reach
  their exact reference traces across three ticks. A late seek enters the
  first frame of new authored descendants before the current `exitFrame`.
- `TextField.setSelection` exposes caret and range offsets in UTF-16. The
  input and rendering paths preserve the selection as focus moves between
  fields. [Text and focus](AVM2_TEXT_REFLECTION.md)
- Calling an authored class as a function performs type coercion with the
  runtime class identity. The regression checks successful casts, null,
  incompatible objects and incorrect arity. The main AVM2 timeline receives
  the default name `root1` when the caller leaves its name unset.
- Workers pass direct authored and built-in class references in arguments
  and captured registers. The worker resolves them in its own application
  domain and may reassign its local copy.
- The compiler reads public classes, constructors and instance trait
  signatures from selected SWC ABC blocks. Build and Debug bind source
  subclasses through a binary chain rooted in Object, Sprite, MovieClip or
  SimpleButton. The fixture uses two separate archives, `super` arguments,
  inherited accessors and a checked override with an optional parameter.

[Class coercion fixture](../tests/fixtures/avm2/demo/ClassCastMovie.as) ·
[Closure arity fixture](../tests/fixtures/avm2/demo/VariadicMovie.as) ·
[SWC class metadata](../../linker/swl_swc_class.md) ·
[Binary inheritance fixture](../tests/fixtures/avm2/project/inheritance/BinaryDocument.as3)

### Acceptance

Both FlashVM engines passed 126 scenarios on Linux x86-64. The x86,
ARMv7, AArch64, RV32 and RV64 profiles under QEMU each passed 95 scenarios
and 20 CTests. These runs include 12 exact external timeline traces,
23 external XML inputs in both Flex optimization modes, both late-seek
variants and native Build and Debug with binary SWC bases. The catalogue
resolved all 263 Player 9 definitions.

The host AVM2 and StyxRPC CTest selection passed 42 tests. Eleven standalone
entries requiring fixture arguments were skipped in that invocation. Separate
runs covered native and Flex live cells and mixed RPC in both DisVM modes
over Unix and TCP, twelve runs total. The font-enabled x86-64 profile passed
the TextField selection fixture with both engines and optimizer settings.
With SDL2 dummy video, the four maximized SVG Test runs and two shelf
Debug Start runs passed. FIR passed 90 CTests, the Coco/R AS3 frontend 10
and SWL 7.

The x86-64 font-enabled [timeline sample](#timeline-benchmark-and-external-corpus)
used 200 opens and 1,400 advances per engine. Average CPU times in µs for
load/first frame, advance and collection were 811, 41 and 24 in the interpreter
and 980, 58 and 27 in JIT.

### Remaining work in v0.2186

Exact traces remain open for `swf_9_goto_in_construct_frame` and
`swf_9_goto_in_added_handler_order`. SWC inheritance still needs protected
members, direct binary interfaces and binary chains through source bases.
The compiler needs source dependency discovery, more declaration forms and
generic signatures. The stage table
also tracks wider Player 9 member, E4X, independent movie and device coverage.

<a id="current-series--v02185"></a>

## v0.2185

- Build and Debug evaluate computed instance fields and constants in
  declaration order before base constructor arguments, with separate values
  for each new instance. Literal defaults are available from allocation.
  The paired debugger stops in a field initializer and steps into its call.
- Omitted formal and result annotations become `*` in native signatures.
  A bare return or fallthrough under a wildcard result yields `undefined`.
  Native and Flex releases match for the signature and initializer fixtures.
- SWL selects reachable SWC DoABC blocks through package references and
  SymbolClass bindings. It retains full archives when computed or reflective
  lookups prevent selection. The combined art and scoring archive now plays
  in the inheritance scenario, including the sprite pixels and Debug source
  steps.
- An ordinary public XML or XMLList call consults the live prototype.
  Explicit AS3-qualified calls use the corresponding intrinsic. Ordinary
  child reads retain E4X selection semantics.
- Sprite `startDrag` and `stopDrag` use the player drag state with an optional
  bounding rectangle. The motion test checks the target across GC and
  stops the drag through mouse input.
- AVM2 workers restore built-in class references by ID in their own domain.
  The paired test uses `ColorTransform` and `Ref` in static and package
  slots, verifies changes stay in the worker and checks the rejection of
  an owner display object.

[Instance initializer](../tests/fixtures/avm2/project/DefaultsDocument.as3) ·
[Wildcard signature test](../../fir/v1/tests/abc_signatures.c) ·
[SWC dependency selection](../../linker/swl_link_swc_reachable.md) ·
[Prototype overrides](../tests/fixtures/avm2/demo/E4XPrototypeMovie.as) ·
[Sprite drag test](../tests/avm2_sprite_drag.cpp) ·
[Worker class aliases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

### Acceptance

On Linux x86-64, x86, ARMv7, AArch64, RV32 and RV64, the FlashVM
interpreter and JIT matched native Build/Debug and Flex builds. The external
E4X selection now covers 23 cases in both Flex optimization modes.
The raster and StyxRPC host matched 120 cases. Each of the five minimal QEMU
profiles matched 88 cases and passed 20 CTests. The suite includes authored
timeline and input, library loading, resource relocation, Socket and both
charset builds. All 263 Player 9 catalogue definitions resolved.

Twelve FlashVM–DisVM runs covered Flex and native worker class aliases
and mixed RPC over Unix sockets and TCP in both DisVM modes. Debug Start
and all four maximized SVG Test variants passed on x86-64 with SDL2 dummy
video. FIR passed 90 CTests, the standalone Coco/R frontend passed 10
and SWL passed 7.

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) took
639 µs CPU in the interpreter and 688 µs in JIT to load and run the first
frame. An advance averaged 31.7 and 37.9 µs, and collection 23.5 and 22.2 µs
over 1,400 advances per engine.

### Remaining work in v0.2185

Wider declaration syntax, generic signatures, authored inheritance from
opaque SWC classes and source dependency discovery remain open. External
timeline cases for navigation from frame construction, `enterFrame` and
`added` handlers still fail. The stage table also tracks additional Player 9
APIs, broader E4X corpus coverage, independent movies and native devices.

<a id="current-series--v02184"></a>

## v0.2184

- The Coco/R frontend stages static field and const expressions in declaration
  order, including references to earlier fields, calls and short-circuit
  conditions. The ABC class initializer stores the results in typed slots.
  A field read before its initializer sees the type's default value.
- AVM2 makes the class visible to its own initializer and the methods it calls.
  The script still publishes the class through its normal `initproperty`.
  Build and Debug produce the same trace as Flex with optimization on and off.
  In both DisVM modes the paired debugger stops in the initializer and steps
  into the authored static method.
- The SWC art fixture now links its embedded sprite independently of the
  function that uses the authored scoring interfaces. The release, debug,
  labeled and standalone art films all play. The tests verify bitmap, glyph,
  morph and button pixels, the labeled frame callback, the root playhead
  and a source step into the inherited override.

[Static initializer fixture](../tests/fixtures/avm2/project/Payload.as3) ·
[Class lookup during initialization](../src/avm2/script.cpp) ·
[Native inheritance and SWCs](../../ide/dis/examples/as3-inheritance/README.md)

### Acceptance

On Linux x86-64, x86, ARMv7, AArch64, RV32 and RV64, the FlashVM
interpreter and JIT matched native Build and Debug traces and both Flex
builds. Nine external timeline cases, all 16 external XML cases,
seven repository E4X cases, Socket and both charset builds matched.
Eight paired DisVM runs covered live cells and mixed RPC over Unix sockets
and TCP. All 263 Player 9 catalogue definitions resolved.

The raster and StyxRPC host profile passed 42 CTest cases and ran the
input-dependent project and inheritance checks separately. The five
minimal QEMU profiles passed 20 CTest cases each. Coco/R passed 10 checks
and FIR passed 89. Debug Start and all four maximized SVG Test variants
passed on x86-64 using SDL2 dummy video.

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) took
566 µs CPU in the interpreter and 697 µs in JIT to load and run the first
frame. One advance averaged 27.0 and 33.8 µs, and collection 19.7 and 19.8 µs
over 1,400 advances per engine.

### Remaining work in v0.2184

Broader declaration syntax, instance field expressions, generic signatures,
native source inheritance from SWC classes and selection of individual
dependency scripts within a SWC remain open. The stage table also tracks
additional Player 9 member behavior, timeline and asset edge cases, XML
prototype overrides, third-party films and native device checks.

<a id="current-series--v02183"></a>

## v0.2183

- **Static traits.** The Coco/R frontend and native ABC emitter support
  typed static fields and constants, getters and setters, and methods
  with typed and optional parameters. One `var` or `const` declaration
  can list multiple typed fields. Each constant takes a literal value.
- **Qualified access.** Build and Debug support class-qualified reads,
  writes, compound assignments and calls. The class resolves before
  arguments evaluate. A compound assignment reads the field before
  evaluating its right side. Local bindings still take precedence over a
  class with the same short name. Explicit namespace qualifiers and
  callbacks bound to authored class methods are covered.
- **Link checks and Debug.** Authored class metadata checks visibility,
  writable properties, argument count and the use of void results.
  The player resolves the members of opaque SWC classes and native
  classes at runtime. Debug stops at the class-qualified call site and
  steps into the authored method or the Flex SWC initializer and method.

[Authored class fixture](../tests/fixtures/avm2/project/Payload.as3) ·
[Call and assignment order](../tests/fixtures/avm2/project/DefaultsDocument.as3) ·
[Native caller of a SWC class](../tests/fixtures/avm2/project/swc/SwcQuote.as3) ·
[Static debugger probe](../tests/avm2_project_debug.inc)

### Acceptance

Build and Debug in both DisVM engines emitted SWF 9. On Linux x86-64, x86,
ARMv7, AArch64, RV32 and RV64, the FlashVM interpreter and JIT played the
native exports and matched the independent Flex class trace with
optimization on and off. The Flex builds of all 16 external XML cases
and seven repository E4X fixtures also matched in both optimization
modes. Nine external timeline cases, Socket and both charset builds passed.

x86-64 used the raster profile with StyxRPC. It passed 42 CTest cases
and checked native document, source debugger and Socket separately with
movie arguments. Authored input, bitmaps, filters, timers, `loadBytes`
and optional Player 9 host services also passed on x86-64.
The five QEMU targets used the minimal profile without
StyxRPC and each passed 20 CTest cases. Linked SWC symbols received
distinct character IDs and both native Constructors exports played.
All eight DisVM pairings passed. All 263
Player 9 definitions resolved. Ten Coco/R frontend and 89 FIR checks passed.

Debug Start on the right shelf and all four maximized SVG Test variants
passed with the text profile and SDL2 dummy video.
[Debug Start test](../../ide/tests/check_movie_debug_session.py) ·
[Maximized SVG Test](../../ide/tests/check_movie_test_maximize.py)

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) used
577 µs CPU in the interpreter and 748 µs in JIT to load and run the first
frame. An advance averaged 28.5 and 42.9 µs, and collection 20.8 and
24.2 µs over 1,400 advances per engine.

### Remaining work in v0.2183

The compiler still needs nonliteral static initializers, broader
declaration syntax, generic signatures and inheritance from SWC classes
in native source. Wider Player 9 member coverage, timeline and asset edge
cases, XML prototype overrides, additional independent movies and native
device checks remain open in the stage table. The `Inherited.swf`
asset playback returned [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) in the raster and text
profiles. The v0.2181 fixture returned the same status in both profiles.
The Debug export ended before its first expected source stop.

<a id="current-series--v02182"></a>

## v0.2182

- **XML methods.** XML and XMLList expose callable native methods through
  their prototype objects. `Function.call` and `Function.apply` use the
  supplied receiver for a prototype method. An `AS3`-qualified method read
  retains the original XML receiver. The `in` operator checks XML children,
  attributes, indices and public prototype members. Ordinary E4X property
  reads keep selecting XML nodes. `Object.prototype.toString` reports a
  class label, including `[object XMLList]`.
- **CDATA.** E4X retains the original section even when it contains only
  whitespace or is empty. Text queries see its content and `toXMLString`
  retains the section delimiters. `XMLDocument` exposes the payload as
  a type 3 text node and serializes it as text.
- **ABC closures.** Static methods from Flex can capture arguments and
  local variables when the bytecode repeats the global and declaring
  class in its scope chain. XML attribute lookup can call a key object's
  captured `toString` method.

[E4X binding fixture](../tests/fixtures/avm2/README.md#e4x-bindings-and-lexical-lookup) ·
[Prototype methods](../src/avm2/native_prototypes.cpp) ·
[XML parser](../src/standard/xml/xml_parse.cpp) ·
[Closure capture](../src/avm2/bound_method.cpp)

### Acceptance

All 16 external XML traces, seven local E4X fixtures and nine external
timeline traces matched in the interpreter and JIT on Linux x86-64, x86,
ARMv7, AArch64, RV32 and RV64. The XML and E4X source fixtures ran with
Flex optimization on and off. The Socket and charset checks and the native
Build and Debug movie matrix also passed. x86-64 used the raster player
profile with StyxRPC. The five QEMU targets used the minimal profile without it.

On x86-64, 42 selected CTest cases passed and 10 required separate fixture
inputs. Separate source-built runs passed scenes, display events, input,
bitmap, timer, text, Loader.loadBytes and Player 9 host checks. The five
QEMU targets each passed 20 selected CTest cases. Both
DisVM engines passed the native project debugger checks, and all eight
Unix and TCP pairings passed. All 263 Player 9 definitions resolved.
Ten Coco/R frontend and 89 FIR checks passed.

With the text profile and SDL2 dummy video, the right-shelf Debug Start
check passed in both engines. All four maximized SVG Test variants passed
on repetition, including separate workers for the movie and its output.
The first run timed out during the initial SVG window wait for the JIT
frame variant.
[Debug Start test](../../ide/tests/check_movie_debug_session.py) ·
[Maximized SVG Test](../../ide/tests/check_movie_test_maximize.py)

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) used
754 µs CPU in the interpreter and 803 µs in JIT to load and run the first
frame. An advance averaged 39.6 and 46.9 µs, and collection 27.1 and
26.3 µs over 1,400 advances per engine.

<a id="build-the-external-xml-corpus"></a>

### Build the external XML corpus

Use the [pinned Ruffle revision](#timeline-benchmark-and-external-corpus)
for the XML sources and expected output. The builder uses a Flex Sprite
entry for fixtures that need one. For `xml_basic`, it compares the XML
body without the original test's final root-class linkage diagnostic.
That diagnostic remains a separate SWF compatibility case.

```sh
python3 flashVM/tests/fixtures/avm2/build_xml_reference.py \
  --mxmlc "$FLEX_HOME/bin/mxmlc" --playerglobal "$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
  /path/to/ruffle/tests/tests/swfs/avm2 build/swf9/xml-reference
for movie in build/swf9/xml-reference/xml_*/*.swf; do
  build/swf9/flashvm_tests_avm2_timeline --reference "$movie" "${movie%/*}/output.txt" 1 || exit
done
```

### Remaining work in v0.2182

The completion matrix still needs broader Player 9 member coverage,
additional timeline and display cases, native host and device tests and
independent movies beyond this corpus. The AS3 compiler still needs
broader declaration syntax, generic signatures, class-qualified static
access and source inheritance from SWC classes. Prototype overrides on XML
instance calls and native prototypes of other built-in classes need
separate implementation and checks.

<a id="current-series--v02181"></a>

## v0.2181

- **Reference types.** Build and Debug preserve qualified class and interface
  types in fields, accessors, formals and results, including package functions.
  Class-typed locals support reassignment and typed parameters accept a
  `null` default. Class and interface signatures are linked using their
  qualified names.
- **Construction and type tests.** The compiler links references to classes
  from source and SWC libraries. It checks authored constructor arity
  and emits the ABC operations for `as` and `is`. Source diagnostics cover
  missing types, attempts to instantiate authored interfaces, invalid
  constructor arity and mismatched interface parameters or results.

[Typed Build and Debug fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3) ·
[Interface fixture](../tests/fixtures/avm2/project/IValue.as3) ·
[SWC class fixture](../tests/fixtures/avm2/project/swc/SwcQuote.as3) ·
[DisVM dependency resolution](../../disVM/compiler/abc_sources.c)

### Acceptance

Both DisVM engines exported Build and Debug. Linux x86-64 ran natively.
x86, ARMv7, AArch64, RV32 and RV64 ran under QEMU. On each architecture,
the FlashVM interpreter and JIT played the native class, document,
constructor and library fixtures. The class trace matched an independent
Flex SWF 9 build. Nine external timeline traces, the Socket policy and
byte exchange, and both charset builds passed.

x86-64 passed 22 selected CTest checks and both end-to-end debugger runs.
The five QEMU targets each passed 20 selected CTest checks. All eight
DisVM pairings over Unix sockets and TCP passed. All 263 Player 9 names
resolved. Ten Coco/R frontend and 89 FIR checks passed.

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) used
620 µs CPU to load and run the first frame in the interpreter and 711 µs
in JIT. An advance averaged 30.7 and 38.4 µs, and collection 21.8 and
23.0 µs over 1,400 advances per engine.

<a id="remaining-v02181-work"></a>

### Remaining work in v0.2181

Eleven of 16 selected XML traces from the [pinned Ruffle corpus](#timeline-benchmark-and-external-corpus)
matched on all six architectures. Flex compiled the fixtures for SWF 9.
The tests for `xml_attribute`, `xml_basic` and `xml_ignore_white` used a
Sprite wrapper to invoke the original test bodies. Five cases remain open.

| Fixture | Observed result in both engines |
| --- | --- |
| `xml_attribute` | Execution fails with status −3. |
| `xml_basic` | Execution fails with status −4 after `Envelope`. |
| `xml_has_property_via_in` | `propertyIsEnumerable in a` is false where the reference is true. |
| `xml_ignore_white` | Execution fails with status −1 after the first XMLDocument trace. |
| `xml_wildcard` | Execution fails with status −4 after wildcard attribute and child selection. |

The compiler still needs broader package and class syntax, generic signatures,
class-qualified static members and inheritance from SWC classes. The stage
table tracks additional timeline and display cases, API member behavior,
extension coverage, expanded movie acceptance and the profile matrix.

<a id="current-series--v02180"></a>

## v0.2180

- **Integer signatures.** Build and Debug emit `int` and `uint` for
  instance fields, formals and results, including accessors, interfaces and
  package functions. Integer defaults use the signed and unsigned ABC
  constant pools. Out-of-range integer literals in defaults report a
  source error. Coercion on storage preserves 32-bit wrapping. An
  increment expression keeps its numeric result before storage coercion.
- **Locals and calls.** `String`, `int`, `uint` and `*` parameters
  and initialized locals support reassignment. Native source expressions
  distinguish `null` and `undefined`. A standalone call to a package
  function can discard its result. Calls used as expressions reject a
  declared `void` result.
- **Namespace lookup.** `use namespace` opens earlier class and package
  declarations for `this.member` reads, writes, calls and bound callbacks.
  Method and block directives retire at scope exit. Link lookup includes
  matched inherited traits and diagnoses ambiguous references.

[Typed defaults and mutation](../tests/fixtures/avm2/project/DefaultsDocument.as3) ·
[Namespace scopes](../tests/fixtures/avm2/project/Document.as3) ·
[Void package function](../tests/fixtures/avm2/project/Observe.as3)

### Acceptance

DisVM exported Build and Debug in both engines. The exports passed in the
FlashVM interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64, RV32 and
RV64. Each port passed 20 selected CTest checks, nine external timeline
traces, 16 external E4X traces built for SWF 9, the separate wildcard
fixture, Socket and charset checks. The integer project trace also matched
a separate SWF 9 compilation with Flex on all six ports.

On x86-64, two AVM1 reference checks and the end-to-end debugger passed.
Both DisVM engines diagnosed an ambiguous member, a void result used as a
value, and an out-of-range unsigned default. All eight Unix and TCP
pairings passed. All 263 Player 9 names resolved. Ten Coco/R frontend and
89 FIR checks passed.

One [timeline sample](#timeline-benchmark-and-external-corpus) on x86-64
used 0.82 ms CPU to load and run the first frame in the interpreter and
0.98 ms in JIT. An advance took 44.8 and 61.5 µs, and collection 31.1
and 34.3 µs.

### Remaining compatibility checks

Native compilation still needs authored class types, broader declaration
syntax and the remaining AS3 language constructs. The namespace source
profile uses literal URIs and single-member lookups on `this`. The
timeline, display and asset, ABC and library, and extension stages retain
the compatibility work listed below. The catalogue checks definition
lookup. Library members and additional movies need separate checks.

<a id="current-series--v02179"></a>

## v0.2179

- **AS3 types.** Build and Debug emit `Number`, `Boolean`, `String` and
  `*` for instance fields and for results of methods and package functions.
  Accessors preserve their declared types. Field defaults preserve their
  literal kind, including `null` and `undefined`. The fixture reads and
  updates those fields, assigns to an inferred local across a branch and
  evaluates short-circuit and conditional expressions.
- **Namespace traits.** A class or package namespace with a literal URI can
  qualify instance fields, methods and accessors. Use `this.ns::member`
  to select a member or bind a frame callback. The linker resolves aliases
  by URI, keeps public fields with the same spelling distinct and matches
  overrides across authored classes.
- **FIR.** Authored calls and property reads retain their values until the
  consuming operation or the ABC signature applies coercion. Instance and
  package code share the scalar and boxed value operations. The source
  lowerer and verifier are grouped by operation for review.

[Native document fixture](../tests/fixtures/avm2/project/Document.as3) ·
[Typed package function](../tests/fixtures/avm2/project/FrameArrival.as3) ·
[Override fixture](../tests/fixtures/avm2/project/inheritance/Score.as3)

### Acceptance

DisVM exported Build and Debug in both engines. FlashVM ran those exports
in the interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64, RV32 and
RV64. Each port passed 20 selected CTest checks, nine external timeline
traces, 16 external E4X traces compiled as SWF 9, the separate wildcard
fixture from Flex, Socket and charset checks. The x86-64 runs also covered
two AVM1 reference checks and the end-to-end debugger with DisVM in each
engine. All eight DisVM and FlashVM pairings over Unix sockets and TCP
passed. All 263 Player 9 names resolved. Ten Coco/R frontend checks and
89 FIR checks passed.

One [timeline sample](#timeline-benchmark-and-external-corpus) on x86-64
used 0.73 ms CPU to load and run the first frame in the interpreter and
0.93 ms in JIT. An advance took 37.4 and 56.9 µs, and collection 25.8
and 29.9 µs.

### Remaining compatibility checks

The native compiler still needs class-typed and integer fields and results,
void package functions, broader local mutation and unqualified resolution
of custom traits through `use namespace`. The timeline, display and
asset, ABC and library, and extension stages retain the compatibility work
listed below. The definition catalogue covers lookup. Member behavior and
additional movies require their own checks.

<a id="current-series--v02178"></a>

## v0.2178

- **AS3 signatures.** Native Build and Debug emit `Boolean`, `String` and `*`
  alongside `Number` in package functions, constructors, document methods
  and interfaces. Optional parameters retain their literal kinds, including
  `null` for `String` and `undefined` for `*`. Overrides and interface
  implementations compare the declared parameter types. `String` and `*`
  parameters are read-only bindings in this source profile.
- **E4X.** A namespace-set entry of zero resolves any XML namespace.
  The compiler emits `*::` for named and computed keys, named and computed
  attribute selectors, XML property assignment and `delete`. The native
  fixture checks the resulting names, contents and list lengths.
- **Definition lookup.** `getDefinitionByName` initializes a published lazy
  script before returning its class object. A Flex library calls an inherited
  interface method on the resulting native AS3 instance.
- **ARMv7.** Six allocation tests now match the C++98 `operator new` declaration
  used by Zig's C++ library.

[Typed defaults](../tests/fixtures/avm2/project/DefaultsDocument.as3) ·
[E4X edits](../tests/fixtures/avm2/project/Main.as3) ·
[Definition lookup](../src/avm2/reflection.cpp) ·
[Inherited project test](../../disVM/runtime/test_as3_inheritance.py)

### Acceptance

DisVM compiled Build and Debug in both engines. FlashVM ran those exports
in the interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64, RV32 and
RV64. On each architecture, 20 selected CTest checks, nine external timeline
traces, 16 external E4X traces compiled as SWF 9, the separate Flex wildcard
fixture, Socket and the charset fixtures passed.

On x86-64, two additional AVM1 reference checks, two end-to-end debugger
runs and two inherited project runs passed. All eight DisVM and FlashVM
pairings passed over Unix sockets and TCP in both engines. All 263 Player 9
names resolved. Ten Coco/R AS3 frontend and 89 FIR checks passed. The six
corrected allocation tests passed on x86-64 and ARMv7.

One [timeline sample](#timeline-benchmark-and-external-corpus) on x86-64 used
0.65 ms CPU to load and run the first frame in the interpreter and 0.82 ms
in JIT. An advance took 31.2 and 48.0 µs, and collection 22.2 and 26.6 µs.

### Remaining compatibility checks

Native compilation still needs authored traits in custom namespaces,
mutable bindings for all argument types, broader return and slot types,
and the remaining AS3 language constructs. The opcode and library matrix
needs more cases for members and movies outside the checked corpus.

<a id="current-series--v02177"></a>

## v0.2177

- **Native AS3.** E4X evaluates complete opening and closing tag names and
  attribute names in braces. It appends each computed name to the markup,
  following the ABC emitted by Flex, and evaluates substitutions in source
  order. Attribute values and text retain their escaping rules. The source
  profile accepts String constants with a String initializer, including
  inferred types.
- **Namespaces.** Package and class declarations with a literal URI can
  qualify E4X selectors. `use namespace` adds a previously declared URI to
  later XML reads and writes in that scope. A class can use a package
  declaration. Each compiled body materializes its own URI operands.
- **ABC verifier.** A fixed-slot read from a known global, initializer receiver
  or activation can establish that the result is scalar. The verifier rejects
  a later fixed-slot access whose receiver has no possible slot layout. It
  keeps checking unresolved objects at runtime.

[Interpolation fixture](../tests/fixtures/avm2/project/Main.as3) ·
[Package and class fixture](../tests/fixtures/avm2/project/Document.as3) ·
[Verifier](../src/avm2/verify_slot_values.inc)

### Acceptance

DisVM built both the entry script and document class in Build and Debug,
with DisVM running in each engine. FlashVM played those exports in the
interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64, RV32 and RV64.
All six passed 20 selected CTest checks and nine external timeline traces.

On x86-64, two AVM1 reference checks, both native project and debugger runs,
eight paired DisVM and FlashVM runs, ten Coco/R AS3 frontend checks and 89
FIR checks passed. All 263 Player 9 definitions resolved. The 16 selected
external E4X traces matched after compilation for SWF 9 with Flex.

The x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) measured
0.88 ms CPU for load and first frame in the interpreter and 1.04 ms in JIT.
A tick took 42.3 and 59.0 µs, and collection took 31.5 and 32.7 µs.
The all-target ARMv7 Zig build stops in the existing `broadcaster_allocation`
test on the C++98 `operator new` exception specification.

### Remaining compatibility checks

Native compilation still needs authored traits declared under custom
namespaces, broader AS3 typing, additional E4X syntax and the remaining AS3
language constructs. The opcode and library matrix still needs coverage for
members and movies outside the checked corpus.

<a id="current-series--v02176"></a>

## v0.2176

- **Native AS3.** The syntax frontend and Dis IDE Build and Debug share the
  Coco/R markup lexical goal. Native compilation constructs XML and XMLList
  from literals and escapes text and attribute substitutions. The compiler
  emits `namespace` and `use namespace` in the entry script, attribute and
  descendant selectors, explicit namespace qualifiers and `default xml namespace`.
- **ABC verifier.** ABC namespace sets retain the open URIs for computed
  names. The verifier distinguishes a catch scope with slot 1, values with
  no fixed slots and receivers that need a runtime layout check.
- **IDE.** The keyword catalogue reads the AS3 identifier rules used by the
  syntax frontend.

[Native AS3 project](../tests/fixtures/avm2/project/Main.as3) ·
[E4X lexical goal](../../compiler/as3/frontend/grammar/xml-goal.atg)

### Acceptance

Native Build and Debug produce matching traces on x86-64, x86, ARMv7, AArch64,
RV32 and RV64 in the interpreter and JIT. The project fixture covers Unicode
markup, XMLList literals, text and attribute interpolation, two open
namespaces, qualified attributes, descendants and the default namespace.
Each QEMU port passed 18 selected CTest checks, the Socket and charset fixtures
and eight external timeline traces. All 16 selected external E4X traces matched
on x86-64. The x86-64 build passed 22 selected CTest checks, ten syntax-frontend
checks, 515 compiler checks and eight DisVM pairings. All 263 catalogue
names resolved. The desktop help bundle was built using the split grammar.

One x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) measured
0.57 ms CPU to load and run the first frame in the interpreter and 0.68 ms in JIT.
An advance took 27.2 and 37.6 µs, and collection took 19.6 and 21.4 µs.

### Remaining compatibility checks

Native source compilation still needs interpolation in tag and attribute
names, namespace declarations inside packages and classes, full typing and
the remaining AS3 syntax. Full compatibility across SWF 9 opcodes, library
members and movies extends beyond the selected corpus.

<a id="current-series--v02175"></a>

## v0.2175

- **E4X.** Namespace queries see the declared bindings after a prefix
  rebind. Nodes and attributes retain their expanded names. The serializer
  selects their declarations during output. The `in` operator checks child,
  attribute and index keys on XML and XMLList. Name methods report the method
  name in TypeError 1086 for empty and multi-item lists.
- **ABC verifier.** Type flow distinguishes an initializer receiver, a
  method activation and values with a dynamic layout. Known layouts are
  checked for the referenced slot. Unknown receivers are checked at runtime.
- **Compiler.** Native Coco/R source compilation covers `new XML`, `XMLList`,
  `Namespace` and `QName`, public reads and calls, and computed writes.
  Build and Debug create XML from strings, select a child through a QName
  and change an attribute through a computed key.

[XML names](AVM2_XML.md#namespace-editing-and-remaining-coverage) ·
[Native AS3 project](../tests/fixtures/avm2/project/Main.as3)

### Acceptance

All sixteen selected external E4X traces matched in the interpreter and JIT
on x86-64. The three newly passing traces `xml_set_name`, `xml_namespace_methods`
and `xml_children` also matched on x86, ARMv7, AArch64, RV32 and RV64. For
`xml_children`, a Sprite document constructor calls the original static
`Test.test()` entry. The test body and reference trace are unchanged.
The Flex namespace-set fixture with both optimization settings and the native
Build and Debug outputs played on all six architectures in both engines.

Each QEMU port passed 18 selected CTest checks, the Socket and charset fixtures
and eight external timeline traces. On x86-64, all 22 selected CTest checks,
ten Coco/R frontend checks, 515 compiler checks and eight DisVM pairings passed.
All 263 Player 9 catalogue names resolved.

One x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) measured
0.61 ms CPU to load and run the first frame in the interpreter and 0.75 ms in JIT.
An advance took 29.6 and 37.7 µs, and collection took 21.2 and 24.2 µs.

### Remaining compatibility checks

Native source compilation still needs XML literals, namespace declarations
and `use namespace`, and broader AS3 typing and syntax. The verifier checks
known fixed-slot layouts and a bounded set of types at joins. Opcode, API
and movie combinations outside the tested corpus remain open.

<a id="current-series--v02174"></a>

## v0.2174

- **ABC and verifier.** Computed qualified names can read, write and call
  declarations exported by a different ABC block. Visibility starts at the
  published frame. `getslot` and `setslot` type analysis merges locals,
  operands and scopes across branches and handlers. Loading rejects a
  receiver that cannot have slots.
- **E4X.** XML and XMLList match the ABC namespace set and the current XML
  default. Selections retain the name set for later edits. XML and XMLList
  addition retains item identities and order. Processing instructions retain
  leading spaces in output. Whitespace inserted as a text child follows the
  respective XML and XMLList normalization rules.
- **Compiler.** The native FIR backend emits global lookup, construction
  and public `MultinameL` reads and writes. The SWL example prints `42`.

[E4X and global fixtures](../tests/fixtures/avm2/README.md#e4x-namespace-sets-and-computed-globals) ·
[FIR and SWL commands](../../fir/v1/doc/fir1_abc.md)

### Acceptance

The new Flex fixtures matched with and without optimization in the
interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64, RV32 and RV64.
The compiled FIR example and external `xml_tostring` and `xml_normalize`
traces also matched on all six architectures. Each QEMU port passed 18
selected CTest checks, the Socket loopback, the charset fixture and eight
timeline traces. All 22 selected x86-64 CTest checks and ten Coco/R checks
passed. On x86-64, 13 of 16 external E4X traces matched and all 263 catalogue
names resolved. Eight DisVM pairings passed for live cells and mixed RPC.

One x86-64 [benchmark](#timeline-benchmark-and-external-corpus) measured
0.59 ms CPU to load and run the first frame in the interpreter and 0.66 ms
in JIT. An advance took 27.7 and 36.1 µs, and collection took 20.4 and 22.2 µs.

### Remaining compatibility checks

Full verifier types, the remaining opcode and library combinations,
serialization in `xml_set_name` and `xml_namespace_methods`, and loading
`xml_children` remain open. Native Coco/R source compilation still needs
ABC emission for authored namespaces and E4X. The table records the tested
coverage and completion criteria for each of the other stages.

<a id="current-series--v02173"></a>

## v0.2173

- **ABC properties.** The linker retains the namespace candidates of
  `MultinameL`. Runtime resolution checks authored instance and class
  declarations before public dynamic properties. A supplied QName takes its
  own namespace. Scope search and `super` retain their lexical starting point.
- **Inheritance.** Literal and computed names prefer the nearest declaration.
  A same-level conflict raises TypeError 1008. The Flex test covers private
  traits, getters and setters, class slots, calls, construction, fixed-member
  deletion and Dictionary object-key identity.

[Fixture and build command](../tests/fixtures/avm2/README.md#computed-namespace-sets) ·
[Runtime resolver](../src/avm2/runtime_traits.cpp)

### Acceptance

The Flex fixture passed with and without optimization in both engines on
x86-64, x86, ARMv7, AArch64, RV32 and RV64. Each QEMU port passed 18 selected
CTest checks, the Socket loopback, the charset fixture and eight external
timeline traces. The x86-64 build passed 21 CTest checks including native
Build and Debug. The Player 9 catalogue resolved 263 of 263 definitions.
All ten Coco/R frontend checks passed.

In one x86-64 [timeline sample](#timeline-benchmark-and-external-corpus),
an advance took 27.7 µs CPU in the interpreter and 35.3 µs in JIT.
Collection took 21.8 and 20.7 µs, and load through first frame took
0.57 and 0.65 ms respectively.

General namespace-set selection on XML and XMLList, runtime lookup of
qualified script globals, verifier type joins and exact E4X serialization
remain open. Coco/R syntax acceptance covers the source. Its additional
namespace forms still need native ABC emission.

<a id="current-series--v02172"></a>

## v0.2172

- **Scene linking.** Test, Debug and Export share the SWL scene encoder.
  SVG line and curve coordinates land on the absolute twip grid before the
  encoder subtracts successive points. This preserves a thin fill whose
  fractional deltas previously moved the two walls out of alignment.
- **ABC.** Computed namespace and name operands can read or write a base
  accessor and call a base method, including a call whose result is discarded.
  Lookup starts at the lexical base and runs against the original instance.

[Contour regression](../../linker/tests/scene.c) ·
[Runtime superclass fixture](../tests/fixtures/avm2/README.md#runtime-superclass-names)

### Acceptance

The standalone linker passed six tests. In a separate x86-64 raster check,
a long curved fill covered all 799 sampled centerline pixels after linking.
The Flex SWF 9 fixture with and without compiler optimization matched its
trace in both engines on x86-64, x86, ARMv7, AArch64, RV32 and RV64. The
Coco/R AS3 parser accepted the source.

General ABC namespace-set lookup, verifier type joins, exact E4X
serialization, native compilation of more AS3 name forms and expanded
member and external film coverage remain open.

<a id="current-series--v02171"></a>

## v0.2171

- **E4X.** `addNamespace` rebinds a conflicting prefix while preserving the
  URI and identity of existing names. A QName returned for an attribute
  addresses it for reads, writes and deletion. Element, text, comment and
  processing-instruction selections retain a parent for indexed appends.
  Simple XML and singleton XMLLists can call String methods when their
  properties leave the method name free.
- **ABC.** Runtime namespace operands in `findproperty` and `findpropstrict`
  look up class-scope members and still search XML predicates with `with`.
- **IDE.** Debug Start builds open MovieClip AS2 drafts and opens separate
  Source, Watch and Output windows. Shelf cards and minimap markers reveal
  the windows. The maximized SVG editor reaches the top of the desktop.

[E4X fixture](../tests/fixtures/avm2/README.md#e4x-bindings-and-lexical-lookup) ·
[Paired debugger check](../../ide/tests/check_movie_debug_session.py) ·
[Maximized editor check](../../ide/tests/check_movie_test_maximize.py)

### Acceptance

All 263 Player 9 definitions resolved. The new SWF 9 passed with both
optimization modes and both engines on x86-64, x86, ARMv7, AArch64, RV32 and
RV64. Each QEMU port passed 15 selected CTest checks, the Socket loopback,
the charset fixture and eight external timeline traces. On x86-64, 21 CTest
checks passed, including native Build and Debug from DisVM. Coco/R passed 10
syntax checks. Eight paired runs exercised live cells and mixed RPC over a
socket pair and TCP.

An x86-64 [timeline sample](#timeline-benchmark-and-external-corpus) measured
29.7 µs CPU per advance in the interpreter and 40.7 µs in JIT, 21.3 and
22.4 µs for collection, and 0.57 and 0.70 ms for load and first frame.

Open work includes exact namespace formatting, general ABC namespace-set
and `super` lookup, verifier type joins, and wider member, extension and
external film coverage.

<a id="current-series--v02169"></a>

## v0.2169

| Area | Change and check |
| --- | --- |
| Attribute renaming | `setLocalName`, `setName` and `setNamespace` work on retained attached and detached attributes. The test checks identity, a conflicting prefix, a free prefix and deletion after renaming. |
| Indexed attribute creation | Empty direct named attribute selections can append a missing attribute. A matching attribute created after the selection wins over an out-of-range write. |
| Empty selection resolution | A write can create a chain of missing children or use a match created after the read. The fixture checks direct and method selections and ambiguity across several parents. |
| Compiler and IDE | Coco/R accepts the E4X source. Build, Debug and the paired editor checks cover the regular launch and diagnostics paths. |

[XML API and limits](AVM2_XML.md) ·
[SWF fixture](../tests/fixtures/avm2/README.md#e4x-selection-origins-and-attribute-names)

### Acceptance

The Player 9 SWC catalogue resolved all 263 names. The new E4X origin fixture
passed in optimized and unoptimized form in both engines on x86-64, x86,
ARMv7, AArch64, RV32 and RV64. It also checks a conflicting attribute rename,
resolution after guest string conversion changes the tree, and failure before
a staged chain is attached. The prior E4X fixtures and XMLDocument regression
passed. Each QEMU target passed 15 selected CTest checks, the Socket loopback,
the charset fixture and eight external timeline traces.
[Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

External `xml_delete` and `xml_descendants` matched their traces as SWF 9 movies
on all six targets. The external `xml_namespace` and `flash_xml_namespace`
traces also matched on all six after moving their top-level test code into the
document constructor and rebuilding for SWF 9. The original script layout of
those two films returned status −3 when rebuilt for SWF 9.

On x86-64, 46 selected CTest checks passed and ten optional source fixtures
were skipped by CTest. Explicit runs exercised the AVM1 player reference,
input, events, the linked XML filter project, BitmapData, filters, fonts,
image Loader and timers. All twelve DisVM pairings passed. Coco/R passed its
ten syntax tests and accepted E4XOriginMovie. Native Build and Debug passed
with both DisVM execution modes and both FlashVM playback modes.

The paired IDE passed eight Build diagnostic runs, two dirty source close
runs, both Scene list checks and all four Debug Start and maximized SVG Test
variants. The maximized SVG test stalled once before input and passed on repetition.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 measured 27–31 µs CPU per advance in the interpreter and 34–40 µs
in JIT. Collection used 19–22 µs in both modes. Load and first frame used
0.55–0.60 ms and 0.61–0.70 ms respectively.

E4X still needs complete prefix reassignment through `addNamespace`, writable
origins for additional filtered selections and full Flash serialization parity.
ABC still needs general runtime lexical and super lookup, multi-namespace
sets and full verifier conformance. The roadmap tracks the open Player 9
member, AVM1 extension and host integration work.

<a id="current-series--v02168"></a>

## v0.2168

| Area | Change and check |
| --- | --- |
| Live attributes | Selections share one attached XML attribute. Direct and indexed writes update the retained wrapper. Deletion detaches it, including named removals across several elements. |
| XMLList extension | An indexed write past the end of a direct named child selection appends to the selection and its source element. The fixture checks order, a qualified empty selection and ambiguous origins. |
| XMLList normalization | Text and CDATA in selection order merge into the first node, and consumed entries are removed from the list and their parent trees. |
| Paired IDE diagnostics | Four syntax and semantic cases check the editor viewport, pointer, Escape, F8 and typing. The test waits for the dirty-document exit dialog and confirms discard. |

[XML API and limits](AVM2_XML.md) ·
[SWF fixture](../tests/fixtures/avm2/README.md#e4x-live-selections) ·
[Build diagnostic test](../../ide/tests/check_paired_build_error.py)

### Acceptance

The Player 9 SWC catalogue resolved all 263 names. The new E4X selection
fixture and the XML tree, settings and namespace fixtures passed in optimized
and unoptimized form in both engines on x86-64, x86, ARMv7, AArch64, RV32 and
RV64. The external `xml_delete` and `xml_descendants` movies were rebuilt for
SWF 9 and matched their original traces. Each of the five QEMU targets passed
15 selected CTest checks, the Socket loopback, the charset fixture and eight
external timeline traces. [Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

On x86-64, 46 selected CTest checks passed and ten optional source fixtures
were skipped by CTest. Explicit runs exercised the AVM1 player reference,
XMLDocument, input and events, the linked XML filter project, BitmapData,
filters, fonts, image Loader and timers. All twelve DisVM pairings passed.
Coco/R passed ten syntax tests and accepted E4XSelectionMovie. Native Build
and Debug passed with both DisVM execution modes and both FlashVM playback modes.

The paired IDE tests passed all eight Build diagnostic runs, both dirty source
close runs, all four maximized SVG Test and all four Debug Start variants. The
Scene lists passed in both engines on repetition after a startup stall.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
measured 31–37 µs CPU per advance in the interpreter and 40–53 µs in JIT on
x86-64. Collection used 22–29 µs in both modes. Load and first frame used
0.61–0.68 ms and 0.68–0.85 ms respectively.

The E4X plan still includes attribute renaming, empty ancestor selection
resolution, method result origins and exact prefix selection in conflicts.
ABC still needs general runtime lexical and super lookup, multi-namespace
sets and full verifier conformance. The roadmap tracks the open Player 9
member, AVM1 extension and host integration work.

<a id="current-series--v02167"></a>

## v0.2167

| Area | Change and check |
| --- | --- |
| MovieClip source close | The confirmation repaint receives the language in the worker view. The regression reproduces the v0.2166 `paintDesktopEditorText` status −3 and checks both Keep Editing and Discard. |
| Debugger source and Limbo compiler | A missing virtual source allows the next path to be tried. The embedded compiler built with `-fcommon` passes concurrent virtual builds, failure diagnostics and cancellation. |
| E4X tree edits | Ordered insertions, name and index replacement, element and instruction renaming, text normalization and indexed XMLList deletion and replacement. |
| Coco/R | Accept the contextual `dynamic` spelling in bindings and expressions, including qualified E4X access, while recognizing the declaration modifier. |

[E4X edits and remaining coverage](AVM2_XML.md) ·
[SWF fixture](../tests/fixtures/avm2/README.md#e4x-tree-editing) ·
[Source close regression](../../ide/tests/check_clip_close.py)

### Acceptance

The Player 9 SWC catalogue resolved 263 of 263 names. The new E4X tree
fixture and the XML settings, namespace and legacy XMLDocument regressions
passed in interpreter and JIT on x86-64, x86, ARMv7, AArch64, RV32 and RV64.
Each of the five QEMU targets passed 15 selected CTest checks, the Socket
loopback and policy check, and eight external SWF 9 timeline traces.
[Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

On x86-64, 47 selected CTest checks passed and ten optional source fixtures
were skipped by CTest. Explicit Flex runs checked display assets, timers,
scenes and the timeline. All twelve DisVM pairings passed. Coco/R passed its
ten syntax tests and accepted all three E4X sources. Native Build and Debug
passed with both DisVM execution modes and both FlashVM playback modes.

Dirty MovieClip source close, missing debugger source fallback, Scene lists,
maximized SVG Test and Debug Start passed in both engines. Some launches
stalled before scripted input and completed on repetition. The separate
paired Build diagnostic test timed out on `/source.b` with both the v0.2166
and v0.2167 editor sources. The embedded Limbo VFS diagnostic and
cancellation tests passed with `-fcommon`.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 measured 28–32 µs CPU per advance in the interpreter and 39–44 µs
in JIT. Collection used 20–25 µs and 22–26 µs respectively. Load and first
frame used 0.56–0.96 ms and 0.71–0.78 ms respectively.

E4X still needs live attribute entries, origin-name extension of selections,
named edits across several items and full prefix-reassignment parity.
ABC still needs general runtime lexical and super lookup, multi-namespace
sets and full verifier conformance. The roadmap tracks Player 9 member,
AVM1 extension and host integration parity.

<a id="current-series--v02166"></a>

## v0.2166

| Area | Checked behavior |
| --- | --- |
| XML static settings | All five properties, independent and default snapshots, partial restore, reset and a bound method call. |
| E4X nodes | Select, compare and copy comments and processing instructions. A parent's simple content skips both node kinds. |
| Serialization | Compact and indented output, indentation width, attribute escaping and parser whitespace settings. |
| Namespaces | Report declared and in-scope bindings, add or remove a declaration while preserving expanded names and retain ancestor declarations in subtree output and copies. |

[XML API and remaining coverage](AVM2_XML.md) ·
[SWF 9 fixture](../tests/fixtures/avm2/README.md#e4x-settings-and-retained-node-kinds)

### Acceptance

The Player 9 SWC catalogue resolved 263 of 263 names. The new E4X
settings fixture, E4XNamespaceMovie and XmlMovie passed in optimized
and unoptimized form, in both engines, on x86-64, x86, ARMv7, AArch64,
RV32 and RV64. The legacy XMLDocument regression ran on all six ports.
The five QEMU targets each passed 15 selected CTest checks, the Socket
loopback and policy test, and eight external SWF 9 timeline traces.
[Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

On x86-64, 47 selected CTest checks passed. CTest skipped ten optional
source fixtures. The explicit Flex runs also checked the linked XML
filter project and input and display fixtures. All 12 paired transport
runs passed. Coco/R Build and Debug passed with both DisVM execution
modes and both FlashVM playback modes.

Both Scene list checks and all four Debug Start and maximized SVG Test
variants passed. Debug Start timed out once before a successful repetition.
One maximized SVG run reported an AVM1 worker failure while waiting for
the SVG editor to become ready, before the Test command. The repeated
run finished all four variants.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 measured 28–47 µs CPU per advance in the interpreter and
40–66 µs in JIT. Collection used 20–31 µs and 21–33 µs respectively.
Load and first frame took 0.58–0.79 ms and 0.77–1.02 ms respectively.

The Coco/R syntax frontend passed its ten CTest checks and accepted
E4XSettingsMovie. The older E4XNamespaceMovie still encounters a syntax
diagnostic on its variable named `dynamic`. Flex builds both fixtures.
The [external descendants movie](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2/xml_descendants)
was rebuilt for SWF 9 with its expected trace preserved. The reference
comparison now treats newlines inside a trace call as output line breaks.

E4X still needs node renaming, multi-item XMLList mutation and full parity
for prefix reassignments. ABC still needs runtime lexical and super lookup,
multi-namespace sets and full verifier conformance. The roadmap tracks
remaining Player 9 member, AVM1 extension and host integration parity.

<a id="current-series--v02165"></a>

## v0.2165

The Player 9 SWC catalogue still resolves all 263 definitions. This
series extends the ABC and E4X behavior behind four groups of operations.

| Area | Checked behavior |
| --- | --- |
| ABC namespaces | Resolve explicit and runtime Namespace/QName operands for properties, attributes and calls. Decode `pushnamespace`, Namespace defaults and `dxns`/`dxnslate`. Reject an omitted method flag or missing runtime operands. |
| E4X selection | Match expanded names on children, attributes and descendants. Respect prefix rebinding, wildcards, computed keys and qualified filter scopes. Preserve a closure's default XML namespace. |
| E4X changes | Update and delete attributes by URI and local name, preserve namespace declarations, retain the first matching child on text assignment and copy replacements in order. |
| Proxy | Pass the resolved QName to the authored traps, preserving the attribute flag for `flash_proxy::isAttribute`. |

[XML behavior and limits](AVM2_XML.md) ·
[SWF 9 fixture](../tests/fixtures/avm2/README.md#e4x-qualified-names-and-namespace-edits)

### Acceptance

The new namespace fixture and the previous XmlMovie fixture passed in
optimized and unoptimized form, in the interpreter and JIT, on Linux
x86-64, x86, ARMv7, AArch64, RV32 and RV64. On x86-64, 46 selected CTest
checks passed and ten optional source fixtures were skipped by CTest.
Each of the five QEMU targets passed 15 selected CTest checks. The eight
external SWF 9 timeline traces passed on all six architectures. Flex-built
input events and the linked FilterProject also passed in both engines
on x86-64.
[Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

All 12 paired transport runs with DisVM passed. Coco/R Build and Debug
passed in both DisVM modes and both FlashVM playback modes.

Both Scene list checks and all four Debug Start variants passed. In a
separate sequential run, all four maximized SVG shelf Test variants
passed. Two previous runs timed out in JIT while waiting for the SVG
editor to become ready, before the Test command. One also logged an
AVM1 worker execution error. The cause remains open.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 measured 31–40 µs CPU per advance in the interpreter and
44–49 µs in JIT. Collection used 22–26 µs and 24–26 µs respectively.
Startup took 0.60–0.75 ms and 0.74–0.93 ms respectively.

The remaining ABC work includes general runtime lexical and super lookup,
multi-namespace sets and full verifier conformance. E4X still needs XML
settings, explicit namespace editing, comments and processing instructions
and multi-item XMLList mutation. The roadmap also tracks Player 9 member
and display parity, AVM1 extensions and production host integrations.

<a id="current-series--v02164"></a>

## v0.2164

All 263 names exported by the Player 9 SWC now resolve. The eight additions
preserve their package names and provide the following behavior.

| Definition | Checked behavior |
| --- | --- |
| `PrintJob` | EventDispatcher identity, cancellation, page settings and ordered capture and submission through an optional host. The standalone player returns false from start. |
| `TextRenderer` | Context-wide display mode, antialias mode and ADF quality settings, validation and a host operation for advanced font tables. Built-in text rendering continues to use the ordinary rasterizer. |
| `heapDump` | Optional owner callback with a label and a bounded object inventory. The standalone player returns without taking a snapshot. |
| `CustomActions`, `MMEndCommand`, `MMExecute`, `XMLUI` | Typed authoring operations through an explicitly registered host. Standalone reads return empty results. |
| `ProductManager` | EventDispatcher identity and an absent Adobe updater. Installation, download and launch are unavailable. |

The binary stream codec implements readMultiByte and writeMultiByte for
61 character sets. ByteArray, Socket and the AMF3 externalizable streams
share both operations. URLStream supplies the reader. Tests compare all
256 byte values of each single-byte mapping with Python, confirm the
UTF-16 byte orders and exercise counted NUL and EOF. Unknown labels fall
back to UTF-8. East Asian multibyte legacy encodings, host-specific default
code pages and byte-for-byte Flash results for malformed text remain open.

[Host reference](FVM_PLAYER9_SET_CALLBACK.md) ·
[Fixture commands](../tests/fixtures/avm2/README.md#player-9-optional-services-and-character-sets)

### Acceptance

The compatibility sweep checked 263 names on x86-64. The charset and
host-service SWFs passed in optimized and unoptimized form in both engines
on Linux x86-64, x86, ARMv7, AArch64, RV32 and RV64. The five QEMU targets
each passed 15 selected CTest cases, the binary Socket loopback exchange
with its policy veto, and eight external timeline traces.
[Linux port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

On x86-64, 46 selected CTest checks passed. Source-built runs also checked
the optional host, ByteArray with the SDK codec probes, Socket and URLStream
and the AMF3 external stream. All 12 paired tests with DisVM passed. Native
Coco/R Build and Debug passed in both DisVM modes. The desktop checks covered
all four maximized SVG Test variants and, on repetition, both Scene list
runs and all four Debug Start variants. Earlier trials had intermittent
Scene and Debug Start failures on both v0.2162 and this release.

Three x86-64 benchmark samples measured 584–639 µs CPU to load and run the
first frame in the interpreter and 652–708 µs in JIT. Each advance took
29–34 µs and 36–42 µs respectively. Explicit collection took 21–26 µs and
20–24 µs respectively. [Benchmark procedure](#timeline-benchmark-and-external-corpus)

The scope and verifier work continues. The remaining items include runtime
qualified ABC operands, E4X, individual Player 9 member and pixel parity,
AVM1 extension parity and production printer and authoring integrations.

<a id="current-series--v02163"></a>

## v0.2163

Five definitions bring the Player 9 catalogue to 255 of 263 entries.

| Added | SWF 9 playback check |
| --- | --- |
| `flash.utils.Proxy` | Read, write, call, delete, test membership and enumerate through authored overrides. Preserve fixed traits and pass qualified dynamic names as QName values. |
| `flash.net.Socket` | Exchange counted binary data with a loopback peer, including an embedded zero byte, with typed IDataInput and IDataOutput and asynchronous events. Check the host policy veto with the same SWF. |
| `flash.events.WeakFunctionClosure`, `flash.events.WeakMethodClosure` | Retain a weak bound method for a live receiver, let a transient function and receiver expire, and remove a weak method by its receiver and method identity. |
| `flash.profiler.showRedrawRegions` | Paint the requested color on the full viewport boundary in immediate and recorded frame output. |

Socket uses the XMLSocket worker's TCP, cancellation and authorization
path. It buffers raw bytes and flushes them without message terminators.
Multibyte charset conversion remains open. Proxy supports public property
instructions and explicit QName keys. Runtime namespace ABC operands and
full XML attribute and descendant selection remain open. The redraw
diagnostic outlines the full surface because the player redraws the whole
viewport. Offscreen BitmapData draws use the ordinary scene rendering path.

[Source-built checks](../tests/fixtures/avm2/README.md#player-9-proxy-socket-and-weak-listeners)

Eight entries remain open. These are `adobe.utils.CustomActions`,
`MMEndCommand`, `MMExecute`, `ProductManager`, `XMLUI`, plus `PrintJob`,
`TextRenderer` and `heapDump`.

### Acceptance

Proxy and weak-listener fixtures passed in optimized and unoptimized form
in the interpreter and JIT on six Linux architectures. The same matrix
replayed AMF3 media and eight external timeline traces. All five QEMU targets
passed 14 CTest checks and the Socket policy and byte exchange check.
[Port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

On x86-64, 46 selected CTest checks passed. Source-built runs additionally
checked Socket, the redraw pixels, the catalogue, BitmapData and filters,
text, Tab, Loader image handling in the codec-free profile, and timers. The AVM1 XMLSocket transport
regression passed. Twelve paired DisVM and FlashVM runs checked live cells,
interfaces and mixed RPC through socket pairs and TCP. Native Build and
Debug passed in both DisVM engines.
In the final sequential run, all ten desktop IDE checks passed, including
the Scene lists, SVG Test in the maximized editor, and Debug Start with
and without SWD in both DisVM modes. Earlier runs had intermittent
desktop startup failures. The same setup also reproduced a Scene list
startup failure on the v0.2162 baseline.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 measured 31–37 µs CPU per advance in the interpreter and
38–56 µs in JIT. Collection used 20–26 µs and 20–30 µs respectively.
Startup took 0.58–0.70 ms and 0.65–1.02 ms respectively.

<a id="current-series--v02162"></a>

## v0.2162

Nine additions bring the Player 9 SWC catalogue to 250 of 263 definitions.

| Added | Player 9 API | Playback check |
| --- | --- | --- |
| Display and authored text | Video, StaticText, TextSnapshot | Display size before decoding, video attachment and clearing, glyph text, line breaks, search and selection |
| AMF3 dynamic properties | DynamicPropertyOutput, IDynamicPropertyOutput, IDynamicPropertyWriter | Guest-selected properties and a self-reference, type-checked callback and closed output |
| AMF3 externalizable objects | IExternalizable, ObjectInput, ObjectOutput | Registered class, little-endian primitive, cyclic nested graph, shared trait references, trailing ByteArray data and closed input |

Video uses the existing camera and stream attachment path. Static text keeps the
character codes from the embedded font. A snapshot collects the static text in
display order. Text run geometry, hit testing and visual selection highlighting
remain open. AMF3 externalization supports registered ordinary classes in the
current domain. The binary views share the current AMF3 reference tables and
expire when the callback returns. Dynamic property writers cover anonymous data
objects. Ordinary typed AMF objects and AMF0 externalization remain open.

[SWF 9 playback fixture and reproduction](../tests/fixtures/avm2/README.md#player-9-media-and-amf3)

Thirteen catalogue entries remain open. The authoring group includes
`adobe.utils.CustomActions`, `MMEndCommand`, `MMExecute`, `ProductManager`
and `XMLUI`. The two private event closure types are `WeakFunctionClosure`
and `WeakMethodClosure`. The other remaining entries are `Socket`, `PrintJob`,
`heapDump`, `showRedrawRegions`, `TextRenderer` and `Proxy`.

### Acceptance

Both optimized and unoptimized SWF fixtures and nine external timeline
traces passed in the interpreter and JIT on x86-64, x86, ARMv7, AArch64,
RISC-V 32 and RISC-V 64. Each of the five QEMU targets passed 14 selected
CTest checks. The x86-64 StyxRPC build passed 45 CTest checks and the eight
checks that take source-built inputs. The x86-64 codec build without
StyxRPC repeated the media and AMF3 trace, PNG loading and Loader.loadBytes.
[Port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

Sixteen paired runs covered live cells, interfaces and mixed AVM1/AVM2 RPC
through socket pairs and TCP. Native Build and Debug passed with the
DisVM interpreter and JIT.
Ten IDE checks covered the Scene lists, SVG Test in the maximized editor
and shelf Debug Start with and without SWD in both DisVM engines.

Three [timeline benchmark](#timeline-benchmark-and-external-corpus) samples
on x86-64 during the acceptance jobs used 34–75 µs CPU per advance in the
interpreter and 50–88 µs in JIT. Collection used 24–50 µs and 27–62 µs
respectively. Startup took 0.79–1.63 ms and 0.99–1.52 ms respectively.

<a id="current-series--v02161"></a>

## v0.2161

Lookup resolves 241 of 263 Player 9 catalogue definitions. The 34 new
definitions build on the owner-local VM services below.

| Added | Player 9 API |
| --- | --- |
| 14 shared services | XMLNode, XMLDocument, XMLParser, FileReference, FileReferenceList, NetConnection, NetStream, XMLSocket, LocalConnection, SharedObject, Security, ExternalInterface, Camera, Microphone |
| 6 data and media definitions | URLLoader, URLStream, Responder, Dictionary, StyleSheet, SoundMixer |
| 8 display, media and diagnostic definitions | MorphShape, AVM1Movie, AccessibilityImplementation, SetIntervalTimer, IME, Trace, Sound, SoundChannel |
| 6 functions | registerClassAlias, getClassByAlias, sendToURL, describeType, profile, enterDebugger |

The legacy XML API reuses the native tree and keeps child and attribute
identity across script calls. XMLParser reads counted start, end, text,
CDATA and declaration tokens into XMLTag. Dictionary distinguishes object
identities and scalar key types and can keep weak object keys. StyleSheet
builds a table of selectors and copied declarations. TextField rendering
from StyleSheet and a complete CSS parser remain open.
[Service bindings](../src/avm2/library_services.cpp) ·
[Dictionary](../src/avm2/library_dictionary.cpp) ·
[XML parser](../src/avm2/library_xml_parser.cpp) ·
[StyleSheet](../src/avm2/library_styles.cpp)

URLLoader and URLStream read the host's movie-relative VFS. Their success
and failure events use the active AS3 call budget. URLStream reuses the
ByteArray reader. The URLRequest implementation currently provides a URL.
The response-free sendToURL submits a GET to the authorized host data
service. Shared networking and media entry points use the host's existing
permissions and providers. The shared services expose the implemented
members listed in the native binding table. Full AS3 event adapters,
remote networking behavior and complete device and file-picker coverage
remain open.
[Data services](../src/avm2/library_data.cpp) ·
[Shared member table](../src/avm2/library_legacy_members.inc) ·
[Sound and SoundChannel](../src/avm2/library_sound.cpp)

Aliases support owner-local registration and lookup. Integration with
typed AMF object encoding remains open. describeType reports class
identity and supported authored public traits. Trace can call a listener
on method entry. profile controls capture in the VM sampler and
enterDebugger requests the attached debugger's next stop. The IME
reflects the absence of an input adapter. The accessibility base
provides its writable state.
[Utility bindings](../src/avm2/library_service_globals.cpp) ·
[Diagnostics](../src/avm2/library_diagnostics.cpp)

[Build both Flex variants](../tests/fixtures/avm2/README.md#build-graphics-tests)
and use the [service fixture](../tests/fixtures/avm2/demo/Player9ServicesMovie.as)
with the in-memory VFS oracle in both engines.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --service-reference \
    "build/swf9/fixtures/Player9Services-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-services.txt 2
done
```

The x86-64 StyxRPC profile passed 45 CTest checks and eight more checks
with their SWF fixtures. The codec profile repeated PNG and memory Loader
checks. Each of the five QEMU targets passed 14 selected CTest checks.
Both service fixture builds and nine external timeline traces matched
in the interpreter and JIT on Linux x86-64, x86, ARMv7, AArch64,
RISC-V 32 and RISC-V 64.

On x86-64, 16 paired runs with DisVM passed on socket pairs and TCP.
Native Build and Debug, Scene lists, SVG Test in the maximized editor
and shelf Debug Start covered both DisVM engines. Three
[timeline measurements](#timeline-benchmark-and-external-corpus) made
during concurrent acceptance jobs gave 45–68 µs CPU per advance in the
interpreter and 61–87 µs in JIT.

<a id="current-series--v02160"></a>

## v0.2160

Catalogue lookup resolves 207 of 263 Player 9 definitions, up from 174.
The 33 added definitions are tested from ActionScript in SWF 9.

| Added | Player 9 API |
| --- | --- |
| 4 names and namespaces | Namespace, QName, AS3, flash_proxy |
| 3 domain classes | ApplicationDomain, SecurityDomain, LoaderContext |
| 1 menu class | ContextMenu |
| 8 host definitions | Keyboard, Mouse, System, Capabilities, Accessibility, FSCommand, fscommand, navigateToURL |
| 17 sampler definitions | Sample, StackFrame, NewObjectSample, DeleteObjectSample, startSampling, pauseSampling, stopSampling, clearSamples, getSamples, getSampleCount, getSize, getMemberNames, getInvocationCount, getGetterInvocationCount, getSetterInvocationCount, isGetterSetter, _getInvocationCount |

ApplicationDomain looks up definitions in the selected movie and its parent
domains. An isolated domain can resolve built-ins. An ordinary Loader
request accepts a default LoaderContext and exposes the loaded domain
through LoaderInfo. That domain uses a weak reference to its parent movie
domain. Custom domain placement and policy loading remain open.
Namespace and QName expose typed values. XML namespace operations and
script-defined Proxy dispatch still need E4X and Proxy runtime work.
[Domain implementation](../src/avm2/library_domains.cpp) ·
[Loader fixture](../tests/fixtures/avm2/demo/LoaderBytesMovie.as)

InteractiveObject retains its ContextMenu. Cloning copies built-in flags
and custom items. Mouse visibility and keyboard locks use the current input
state. FSCommand and navigation use the synchronous host URL callback.
The host owns navigation, and the supported URLRequest path uses the
default method and empty data. System provides collection, a shallow VM
memory estimate and a code-page setting. Clipboard, IME, host accessibility
and native menu rendering remain open.
[Menu and value implementation](../src/avm2/library_objects.cpp) ·
[Host bindings](../src/avm2/library_host.cpp)

Sampling records VM method entries, object allocations and collection
with bounded context-local storage for 256 records, 256 tracked identities
and up to four copied method labels per record. Samples expose names and
timestamps. Source line and path fields have default values. Allocation
samples use weak references, so a saved sample can outlive its object.
Size estimates are shallow. Member and invocation queries cover supported
public traits, native properties and managed objects.
[Sampler API](../src/avm2/library_sampler.cpp) ·
[Sampling state](../src/core/sampler_state.cpp)

[Build both Flex variants](../tests/fixtures/avm2/README.md#build-graphics-tests)
and use the [AS3 fixture](../tests/fixtures/avm2/demo/Player9HostMovie.as)
to check lookup, values, domain and menu identity, calls, and sampler GC
lifetime in the interpreter and JIT.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Host-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-host.txt 1
done
```

The x86-64 StyxRPC build passed 45 CTest checks and eight more checks
with their SWF fixtures. The codec build repeated PNG image loading and
memory Loader checks. A host probe received both URL requests and read
the updated cursor state through the existing callback and input APIs.

Each of the five QEMU targets passed 14 selected CTest checks. Both SWF 9
fixture builds and nine external timeline traces matched in the interpreter
and JIT on Linux x86-64, x86, ARMv7, AArch64, RISC-V 32 and RISC-V 64.

Sixteen paired runs with DisVM passed on x86-64 across both engines,
socket pairs and TCP. Native Build and Debug passed in both DisVM
engines, as did the Scene lists, maximized SVG Test and Debug Start
regressions. Three [timeline benchmark](#timeline-benchmark-and-external-corpus)
samples on x86-64 gave 33–43 µs CPU per advance in the interpreter
and 63–67 µs in JIT, and 27–34 and 34–36 µs per collection.

<a id="current-series--v02159"></a>

## v0.2159

Lookup resolves 174 of 263 Player 9 definitions. The increase of 48
includes 32 definitions with newly implemented APIs and reflection for
16 previously implemented functions and constants.

| New definitions | Player 9 API |
| --- | --- |
| 14 sealed records and menu items | AccessibilityProperties, ID3Info, SoundLoaderContext, SoundTransform, URLRequestHeader, FileFilter, PrintJobOptions, TextLineMetrics, CSMSettings, TextExtent, TextRun, ContextMenuBuiltInItems, XMLTag, ContextMenuItem |
| 6 event classes | AsyncErrorEvent, ContextMenuEvent, IMEEvent, NetFilterEvent, NetStatusEvent, SyncEvent |
| 9 string functions | decodeURI, decodeURIComponent, encodeURI, encodeURIComponent, escape, unescape, escapeMultiByte, unescapeMultiByte, isXMLName |
| 3 definitions | IEventDispatcher, URLVariables, PrintJobOrientation |

The fixture checks defaults, coercion, cloning and retained references.
URLVariables decodes repeated fields, form spaces and UTF-8, then serializes
the fields for a round trip. The fixture uses IEventDispatcher on a native
ContextMenuItem. Host menu rendering, mixer integration and linking an
authored class with direct implements IEventDispatcher remain open.

[Build the two SWF 9 variants](../tests/fixtures/avm2/README.md#build-graphics-tests)
and compare their trace in both engines.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Library-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-library.txt 1
done
```

[AS3 fixture](../tests/fixtures/avm2/demo/Player9LibraryMovie.as) ·
[Records](../src/avm2/slot_records.cpp) ·
[URLVariables](../src/avm2/url_variables.cpp)

The x86-64 StyxRPC build passed 45 CTest checks and eight more checks
with their SWF fixtures. Both image Loader paths passed, including a PNG
load followed by a truncated replacement in the codec build. Each of the
five QEMU targets passed 14 selected CTest checks. Both builds of the new
fixture and nine external timeline traces matched in the interpreter and
JIT on all six Linux architectures.

The x86-64 build passed 16 paired runs with DisVM. Native Build and Debug
and the Scene lists, SVG Test and Debug Start checks ran in both DisVM
engines. Three [timeline benchmark](#timeline-benchmark-and-external-corpus)
samples on x86-64 gave 40–48 µs CPU per tick in the interpreter and
51–85 µs in JIT while cross builds were running.

<a id="current-series--v02158"></a>

### v0.2158

The Player 9 SWC supplied the constant values, constructor signatures and
inheritance used by the new runtime classes. Definition lookup now resolves
126 of 263 entries. Both builds of the fixture check static and computed
constant reads, exact error types, constructor defaults, payload mutation,
clone behavior, typed dispatch and reflection.

| New definitions | Player 9 API |
| --- | --- |
| 13 option classes | SWFVersion, URLLoaderDataFormat, URLRequestMethod, SharedObjectFlushStatus, IMEConversionMode, SecurityPanel, AntiAliasType, GridFitType, TextColorType, TextDisplayMode, TextFormatDisplay, KeyLocation, XMLNodeType |
| 6 errors | DefinitionError, UninitializedError, InvalidSWFError, MemoryError, ScriptTimeoutError, StackOverflowError |
| 8 events | TextEvent, ErrorEvent, SecurityErrorEvent, DataEvent, ActivityEvent, FullScreenEvent, HTTPStatusEvent, StatusEvent |

The existing IOErrorEvent supports constructor calls and derives from
ErrorEvent. The image Loader fixture checks that a real I/O error reaches
an ErrorEvent listener and preserves its text in a clone.
[Definition fixture](../tests/fixtures/avm2/demo/Player9DefinitionsMovie.as) ·
[Loader fixture](../tests/fixtures/avm2/demo/LoaderImageMovie.as)

After [building the Flex fixtures](../tests/fixtures/avm2/README.md#build-graphics-tests),
compare each new SWF 9 build with the expected trace.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/Player9Definitions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/player9-definitions.txt 1
done
```

The x86-64 StyxRPC build passed 45 CTest checks. Eight further checks
ran with their SWF fixtures. Both Loader image paths passed, including
a successful PNG load followed by a truncated replacement in the codec
build. Each of the five QEMU targets passed 14 selected CTest checks.
The new fixture's two builds and nine external timeline traces matched
in both engines on all six Linux architectures.

The x86-64 build passed 16 paired runs with DisVM. The IDE checks covered
Scene lists, SVG Test with the editor maximized, and Debug Start with
and without SWD. Three [timeline benchmark](#timeline-benchmark-and-external-corpus)
samples gave 33–41 µs CPU per tick in the interpreter and 55–67 µs in JIT.

<a id="current-series--v02157"></a>

### v0.2157

Ten display option classes expose 48 constants. The SWF 9 fixture compares
them with static references from the Player 9 SWC in both engines. It also
checks `DisplayObject.blendMode`, Stage policy, Graphics strokes and
BitmapData channel copying. [AS3 fixture](../tests/fixtures/avm2/demo/DisplayOptionsMovie.as)

Build and Debug check Coco/R reads and writes of `blendMode`. Five QEMU
ports without StyxRPC passed 14 selected tests each and both builds of the
display options fixture. Nine external timeline traces matched on all six
Linux architectures. The x86-64 profile with StyxRPC passed 16 paired runs.

After [building the Flex fixtures](../tests/fixtures/avm2/README.md#build-graphics-tests),
run both variants against the expected trace.

```sh
for optimize in false true; do
  build/swf9/flashvm_tests_avm2_timeline --reference \
    "build/swf9/fixtures/DisplayOptions-$optimize.swf" \
    flashVM/tests/fixtures/avm2/demo/display-options.txt 1
done
```

Three x86-64 samples of the [timeline benchmark](#timeline-benchmark-and-external-corpus)
gave 36–43 µs CPU per tick in the interpreter and 53–60 µs in JIT.

<a id="current-series--v02156"></a>

### v0.2156

The SWF 9 importer retains raw depth zero for AVM2 placement and removal.
It accepts a zero-frame DefineSprite consisting of its header. A class linked
to that symbol gets one blank native frame. A seek requested during construction
finishes on the current tick after `frameConstructed`. The external
`swf_9_queued_goto_scripts_construct` trace checks two ticks with construction,
a named child at depth zero, queued frame scripts and `exitFrame`.
[SWF importer](../src/swf/timeline_read.cpp) ·
[Frame phases](../src/avm2/frame_phases.cpp)

The link step admits DefineFont2/3 subclasses and Flex's DefineFontName
metadata. The font tests check both optimized and unoptimized SWFs, including
the embedded glyph pixels after a Loader unload and collection of its domain.
The paired AS3 Build and Debug regression reads both label properties on a
named frame and checks its output before the initial `exitFrame`.
[Font checks](../tests/fixtures/avm2/README.md#embedded-fonts) ·
[Compiler fixture](../tests/fixtures/avm2/project/StatefulDocument.as3)

The x86-64 StyxRPC profile passed 16 paired runs over socket pairs and TCP.
On x86-64, 45 checks ran through CTest and the eight fixture-dependent checks
also ran with their source-built inputs. Scene lists, SVG Test and AS2 Debug
Start with and without SWD passed in both DisVM engines.
The five QEMU targets with StyxRPC disabled each passed 14 selected tests.
The nine external timeline traces and both font-library traces matched in
the interpreter and JIT on all six Linux architectures.
[Port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

<a id="current-series--v02154"></a>

### v0.2154

Self-navigation requested during a frame script runs after its return. The
script reads the original frame until it returns. A seek to the same frame
updates playback without rerunning its script. The external
`swf_9_queued_goto_scripts` and `movieclip_queued_noop_goto_swf9` traces check
frame and event order.
[Navigation](../src/avm2/frame_phases.cpp) · [Timeline check](../tests/avm2_timeline.cpp)

**Build → Test** on the right shelf executes the AS2 movie on a guest thread.
The desktop receives completed frames and trace output. Test Movie and
Output each have a placement worker. The maximized SVG editor follows the
desktop camera and keeps its normal stacking.
[IDE regression](../../ide/tests/check_movie_test_maximize.py)

Both DisVM modes passed the native AS3 Build and Debug checks on x86-64.
The paired cell, interface, mixed RPC and inherited live-cell checks passed
in the interpreter and JIT over socket pairs and TCP, for 16 runs. Each of the
five QEMU ports with StyxRPC disabled passed 14 selected tests. The eight
external timeline traces matched on all six Linux architectures.
[Port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

### v0.2153

The three frame events reach live receivers outside the display tree
on the canonical movie tick. Registration leaves the receiver collectible.
`useWeakReference` makes the callback edge weak. The timeline test collects
before `enterFrame` and checks delivery to the remaining listeners. A
second SWF checks a host frame listener on a retained Loader child after unload.
[Frame subscriptions](../src/avm2/frame_subscriptions.cpp) ·
[GC weak references](../src/gc/common/weak_object.cpp) ·
[Loader regression](../tests/fixtures/avm2/demo/LoaderEventsMovie.as)

`EventPhase` resolves from both static references and `getDefinitionByName`.
Coco/R emits `this.addEventListener`, `this.removeEventListener` and a bound
method with a `*` formal for Build and Debug.
[IDE source regression](../tests/fixtures/avm2/project/StatefulDocument.as3)

`getDefinitionByName` and static references share built-in class bindings.
The tests exercise `Math`, `Endian` and gradient and filter option classes.
[Class identity regression](../tests/fixtures/avm2/demo/TextMovie.as)

On x86-64, Build and Debug passed in both DisVM engines. The paired
cell, interface and mixed RPC suites and the inherited live-cell project
passed over socket pairs and TCP in both engines, for 16 runs.
The five QEMU ports with StyxRPC disabled each passed
14 selected tests. The six external frame traces were checked
on all six Linux architectures.
[Port setup](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

## Checks from earlier series

The native Dis IDE compiler accepts mouse and Tab controls on its supported
display bases. Build and Debug fixtures exercise a `SimpleButton` and a
`MovieClip`, including the effects of assignments inside their constructors.
[Compiler profile](../../ide/COMPILER-SERVICE.md#as3-projects)

AS3 can look up `TextFormatAlign`, `FontStyle` and `FontType` and read their
Player 9 constants. A source-built SWF uses `TextFormatAlign` with `TextFormat`,
checks computed keys and verifies that the class constants are read-only.
[Text reference](AVM2_TEXT_REFLECTION.md)

The worker graph fixture carries two paths to one `Ref` inside a copied
object. An update made by the worker reaches the owner's original cell,
and the returned graph preserves the two paths' shared identity.
[Worker regression](../tests/avm2_worker_values.cpp)

The x86-64 build ran the paired cell, interface and mixed RPC checks in the
interpreter and JIT over a socket pair and TCP, for 12 runs. Five QEMU guest
builds with StyxRPC disabled each ran 14 selected tests covering ABC,
timeline, Loader, events, threads and live cells.
[Port configuration](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)

Dis IDE **Debug → Start** opens AS2 scene snapshots with an empty SWD block
and stops at the first AVM1 action. With symbols it stops at the first mapped line.
[Paired launch regression](../../ide/tests/check_movie_debug_start.py)

The x86-64 pass in the preceding series exercised 49 selected test executables. Eight needed
source-built SWF or debug fixtures outside the default CTest invocation.
Text and PNG checks also ran with fonts and image codecs enabled. The
five QEMU guests ran the same seven language, timeline, Loader, worker, GC
and debugger fixtures. [Flex fixture commands](../tests/fixtures/avm2/README.md)

A script-created `SimpleButton` retains four optional DisplayObjects.
Stage input selects the visible state by testing the independent hit object.
Reading a state returns the same instance and writes replace it by reference.
A subclass can invoke the native constructor without SymbolClass.
[SimpleButton](avm2-display/SimpleButton.md) · [SWF regression](../tests/avm2_simple_button.cpp)

The Dis IDE compiler uses Boolean values for reads and assignments of
`visible` on a native display base and `enabled` on MovieClip and
SimpleButton. The button fixture exercises both properties before returning
from the constructor. [Source regression](../tests/fixtures/avm2/project/BoundButton.as3)

`Async.run` copies native `flash.geom.Matrix` objects. The receiver can call
`translate` on its matrix, and aliases in the returned graph keep their
identity. [Worker regression](../tests/avm2_worker_values.cpp)

Authored DefineButton2 instances expose the same four properties. Their SWF
artwork stays live after collection and state changes. The regression checks
visual replacement, masked input, explicit clearing of the hit area and
interpreter and JIT execution. Coco/R emits reads and assignments in a
SimpleButton subclass in Build and Debug.
[Authored button](../tests/avm2_button.cpp) · [Button audio](../tests/swf_button_sound.cpp)

Remaining work includes device font discovery,
additional parameter and field types, Player 9 API and opcode conformance,
extension parity and performance acceptance.

## Player 9 definition lookup

From the repository root, build the trace runner and the dual-engine playback
test. Set `FLEX_HOME` and `PLAYERGLOBAL_HOME` to the Flex SDK and the directory
containing `9.0/playerglobal.swc`.

```sh
cmake -S flashVM -B build/swf9 -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_BUILD_REFERENCE_RUNNER=ON -DFVM_BUILD_TESTS=ON
cmake --build build/swf9 --target flashvm_reference_swf flashvm_tests_avm2_scalar_build flashvm_tests_avm2_timeline
python3 flashVM/scripts/check_swf9_definitions.py \
  --mxmlc "$FLEX_HOME/bin/mxmlc" --playerglobal "$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
  --runner build/swf9/flashvm_reference_swf --playback build/swf9/flashvm_tests_avm2_scalar_build
```

The harness builds a SWF 9, queries every definition from the SWC and then
compares the trace in the interpreter and JIT. Each output row records one
name's lookup result. All 263 names resolve in v0.2169. The API tests below
record behavior of individual members.

## Timeline, benchmark and external corpus

Run the source-built timeline variants through the benchmark after
[building the Flex fixtures](../tests/fixtures/avm2/README.md).

```sh
flashVM/tests/fixtures/avm2/build-graphics.sh build/swf9/fixtures
build/swf9/flashvm_tests_avm2_timeline --benchmark build/swf9/fixtures/Timeline-*.swf
```

The benchmark checks the trace on every run. It measures process CPU time
from an in-memory SWF through first-frame execution, and separately for
one timeline advance and one explicit collection between ticks.

Three v0.2156 runs on Linux x86-64 with `text-jit.defs` and StyxRPC used 200
opens and 1,400 advances per engine per sample. The ranges are CPU time in
microseconds per operation.

| Engine | Load and first frame | Advance | Collect |
| --- | ---: | ---: | ---: |
| Interpreter | 911–993 | 31–41 | 27–33 |
| JIT | 1,083–1,194 | 57–63 | 31–33 |

The pinned `swf_9_goto_in_…_handler` traces include the first frame, which
FlashVM runs during loading. CTest supplies the number of advances for
each movie. Download `test.swf` and `output.txt` from each registered test.
[Pinned fixture revision](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2)

For all fourteen SWF 9 checks, keep the original fixture directory names
under one local directory. CTest uses the original movie and trace inputs
and prepares the complete-tick prefix in the build directory.
[CTest registration](../cmake/tests/Swf9Reference.cmake)

```sh
cmake -S flashVM -B build/swf9-reference -DFVM_BUILD_TESTS=ON \
  -DFVM_SWF9_REFERENCE_FIXTURES=/path/to/avm2
cmake --build build/swf9-reference --target flashvm_swf9_reference
ctest --test-dir build/swf9-reference -L '^swf9-reference$' --output-on-failure
```

```sh
build/swf9/flashvm_tests_avm2_timeline --reference /path/to/test.swf /path/to/output.txt 4
```

| Navigation handler | Trace comparison |
| --- | --- |
| `exitFrame`, `addedToStage`, `added` | Exact match in the interpreter and JIT. |
| `enterFrame`, `frameConstructed`, `removedFromStage` | Exact match in both engines, including constructor, event and frame-script order. |
| `swf_9_goto_in_enter_frame`, `swf_9_goto_in_enter_frame_simple` | Exact match in both engines over three ticks. |
| `swf_9_queued_goto_scripts`, `movieclip_queued_noop_goto_swf9` | Exact match in both engines using the fixtures' one and two ticks, respectively. |
| `swf_9_queued_goto_scripts_construct` | Exact match in both engines over two ticks, including depth-zero placement and first-tick constructor navigation. |
| `swf_9_goto_in_added_handler_order` | Exact match over five ticks. Ordinary constructors precede the seeks issued in `ADDED`, which run in request order. |
| `swf_9_goto_in_frame_constructed_handler` | Exact match in both engines over five advances. |
| `swf_9_versioning` | Both engines match the two-line version trace after one advance. |
| `swf_9_goto_in_construct_frame` | Exact match over three and four complete ticks, including two invocations of the late child's first script. |

The upstream trace for `swf_9_goto_in_construct_frame` ends during the next
`enterFrame` broadcast. Compare its first 19 lines for the three complete
ticks. The Flash Player 32 projector trace covers the fourth full tick with
25 lines. Download the unchanged movie and trace from the
[pinned fixture](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2/swf_9_goto_in_construct_frame).

```sh
head -n 19 output.txt > frame-constructed-3ticks.txt
build/swf9/flashvm_tests_avm2_timeline --reference test.swf frame-constructed-3ticks.txt 3
```

Other loop removal and timeline reconstruction orderings still need coverage.

## Player 9 API inventory

The Flex SDK `9.0/playerglobal.swc` catalog lists 263 exported definitions.
The counts include classes, interfaces, functions and constants. Use these
counts to track packages while mapping individual members to tests.

| Packages | Definitions by package |
| --- | --- |
| Global package, `adobe.utils` | 44, 5 |
| `flash.display`, `flash.filters`, `flash.geom`, `flash.text` | 33, 13, 5, 21 |
| `flash.events`, `flash.errors`, `flash.ui`, `flash.utils`, `flash.xml` | 26, 7, 6, 23, 5 |
| `flash.media`, `flash.net`, `flash.system` | 9, 26, 11 |
| `flash.accessibility`, `flash.external`, `flash.printing` | 3, 1, 3 |
| `flash.debugger`, `flash.profiler`, `flash.sampler`, `flash.trace` | 1, 3, 17, 1 |

[Native class registry](../src/avm2/builtin_names.cpp) · [Coverage by feature](AVM2_ROADMAP.md) · [Extension fixtures](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

## Tested Player 9 members

| API | Check | Source |
| --- | --- | --- |
| `Stage.addChildAt`, `getChildByName`, `swapChildren`, `removeChildAt`, `tabChildren`, `textSnapshot` | Indices, names, transfers, Tab policy and error #2071 | [Stage](AVM2_SCENES_EVENTS.md#stage-and-delivery) |
| `Stage.focus` | Select a detached node, attach and remove it, then refocus it | [Focus reference](#reference-sources-rebuilt-as-swf-9) |
| `BitmapData.draw` | Exact alpha and erase ARGB trace and pixels, and color-transform frame with upstream tolerance | [Bitmap references](#v02215-source-references) |
| `Error.getStackTrace`, `getDefinitionByName` | Null in release, bound call, typed catches and ReferenceError #1065 | [Error contract](AVM2_ERROR_STACK_TRACE.md) |
| `EventPhase`, `Event.ENTER_FRAME`, `addEventListener(..., useWeakReference)` | Class lookup, phase constants, receiver and weak callback lifetime across GC | [TimelineMovie.as](../tests/fixtures/avm2/demo/TimelineMovie.as) |
| `InteractiveObject.doubleClickEnabled`, `MouseEvent.DOUBLE_CLICK` | Default, opt-in, target identity, event order and bubbling | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.getPixels`, `BitmapData.setPixels` | Clipping, ARGB, ByteArray cursor and endian, EOFError and rendered pixels | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `BitmapData.compare` | Equality, dimension codes, RGB and alpha differences, null and disposed input | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `BitmapData.paletteMap`, `Array.prototype`, `Number.toString(radix)` | Clipping, aliasing, palette conversion, rollback on exceptions, inherited indices, unsigned formatting and transparency | [PaletteMovie.as](../tests/fixtures/avm2/demo/PaletteMovie.as) · [External palette sources and traces](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2) |
| `XML.hasSimpleContent`, `XMLList.hasComplexContent` | Nodes, attributes, empty, singleton and multi-item lists | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Event.clone` | MouseEvent payload, local coordinates and clean dispatch state | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.hitTest` | Point, rectangle, Bitmap and BitmapData, clipping and alpha thresholds | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.text`, `XMLList.text` | Text and CDATA order, parent identity and an empty result | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `XML.settings`, `XML.defaultSettings`, `XML.setSettings` and five static properties | Snapshots, partial restore, reset and formatting | [E4XSettingsMovie.as](../tests/fixtures/avm2/demo/E4XSettingsMovie.as) |
| `XML.comments`, `XML.processingInstructions` and the XMLList methods | Parse flags, instruction targets, ordering, copies and equality | [E4XSettingsMovie.as](../tests/fixtures/avm2/demo/E4XSettingsMovie.as) |
| `XML.namespaceDeclarations`, `inScopeNamespaces`, `addNamespace`, `removeNamespace` | Local and inherited declarations and safe edits | [E4XSettingsMovie.as](../tests/fixtures/avm2/demo/E4XSettingsMovie.as) |
| `MovieClip.enabled` | Default value, excluded custom Tab index and mouse event delivery | [TabMovie.as](../tests/fixtures/avm2/demo/TabMovie.as) · [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `ColorTransform`, `BitmapData.colorTransform` | Typed construction, concatenation, RGB, clipped rectangles and alpha | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.child`, `XMLList.child`, `for...in`, `for each...in` | Indices, attribute names, numeric keys and node identity | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Sprite.hitArea` | Hidden moving hit geometry, target-local coordinates and reset | [HitAreaMovie.as](../tests/fixtures/avm2/demo/HitAreaMovie.as) |
| `DisplayObject.transform`, `Transform` | Local and concatenated snapshots, assignment, pixel bounds and null operand | [TransformMovie.as](../tests/fixtures/avm2/demo/TransformMovie.as) |
| `XML.contains`, `XMLList.contains`, `==` | Namespace URI, attribute order, comparisons with primitive values and ordered lists | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `XMLList.(predicate)`, `with` | Attribute and child predicates, node identity and closure scope | [FilterProject.as](../tests/fixtures/avm2/demo/FilterProject.as) |
| `ByteArray`, `IDataInput`, authored classes and interfaces | Class tests, interface membership, typed cast and TypeError | [PrototypeMovie.as](../tests/fixtures/avm2/demo/PrototypeMovie.as) |
| `Class`, `SymbolClass`, `BitmapData.draw` | A typed Flex asset class constructs a two-frame sprite and preserves its relocated bitmap fill | [assetScore.as](../tests/fixtures/avm2/project/swc-art/art/assetScore.as) |
| `SimpleButton`, `DefineButton2` | Live Up, Over, Down and HitTest states, enabled state, masked targeting, graphics replacement and transition audio. | [Button fixture](../tests/avm2_button.cpp) · [Button audio](../tests/swf_button_sound.cpp) |
| Script-created `SimpleButton` | Four states, reference replacement, independent hit area and Up, Over and Down pixels. | [SWF fixture](../tests/avm2_simple_button.cpp) |

## ABC instructions

The table follows the [decoder](../src/avm2/instruction_decode.cpp), the
[opcode definitions](../src/avm2/opcodes.hpp) and the [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Verified methods use shared execution semantics in the interpreter and JIT.

| Group | Covered | Open |
| --- | --- | --- |
| Stack, registers, numbers and branches | Constants, local registers, `kill`, numeric and bitwise operations, `if*`, `jump`, `lookupswitch`. [Scalar tests](../tests/avm2_scalar.cpp) | Verifier type and branch join conformance. |
| Scope, properties and enumeration | `pushscope`, `pushwith`, `getscopeobject`, `getouterscope`, fixed slots, `MultinameL/LA` and `RTQName/A/L/LA` property operands, `hasnext2`, `nextname`, `nextvalue`. [Property tests](../tests/avm2_worker_values.cpp) · [ABC tests](../tests/avm2_abc.cpp) | General runtime lexical and super lookup and multi-namespace sets. |
| Calls and types | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `instanceof`, `istype`, `astype`. [Classes and interfaces](AVM2_INHERITANCE.md) | `callmethod`, coverage of builtin classes and explicit prototype objects. |
| Exceptions and E4X | `throw`, `newcatch`, typed handlers, `getdescendants`, `checkfilter`, `dxns`, `dxnslate`, qualified XML predicates, XML escaping and named child edits. [Handler tests](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.md) | Additional handler scope checks and the remaining E4X editing operations. |
| Debug data | Embedded files, lines and local declarations in `debugfile`, `debugline` and `debug`. [Breakpoint test](../tests/avm2_source_debug.cpp) | Local names from the source compiler, conditional breakpoints and Flash Player comparison. |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FONTS` | DEFS switch | [cmake/BuildDefinitions.cmake:15](../cmake/BuildDefinitions.cmake#L15) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_FINAL_URL` | macro / define | [include/flashvm/avm1_data.h:18](../include/flashvm/avm1_data.h#L18) |
| `fvm_debug_set_abc_source_condition` | function | [include/flashvm/source_debug.h:75](../include/flashvm/source_debug.h#L75) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `MEDIA` | DEFS switch | [cmake/BuildDefinitions.cmake:14](../cmake/BuildDefinitions.cmake#L14) |
| `NO_FONTS` | DEFS switch | [cmake/BuildDefinitions.cmake:15](../cmake/BuildDefinitions.cmake#L15) |
| `NO_MEDIA` | DEFS switch | [cmake/BuildDefinitions.cmake:14](../cmake/BuildDefinitions.cmake#L14) |
<!-- source-links:end -->
