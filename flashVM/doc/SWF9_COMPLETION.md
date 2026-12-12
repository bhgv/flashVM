# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2129 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The package catalog now links to tested members for pointer input, bitmap transfer and type checks. Complete the individual entries for the other packages and extensions. [Tags](AVM2_SWF9_TAGS.md) · [API](#tested-player-9-members) · [ABC](#abc-instructions) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | `doubleClickEnabled` selects a bubbling double-click on two complete presses and releases over the same target. Remaining work includes platform click timing, word selection in TextField, precise seek ordering and IME. [Events](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | BitmapData `getPixels` and `setPixels` transfer clipped ARGB rows through ByteArray. The tests check cursor, byte order, short reads and rendered output. Flash's alpha rounding, LoaderContext, Sound, NetStream and text APIs remain open. [Display](AVM2_BITMAP_TIMER.md#filters) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | ABC `instanceof` uses class and prototype membership. `is` and `as` cover supported builtins and installed extensions. Authored class text includes its local name. Exposed prototype objects, E4X namespaces and predicates, verifier joins, domains, networking and storage remain open. [Classes](AVM2_INHERITANCE.md) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | A native Table and three live cells travel through one mixed argument and result graph. A worker calls the bound Table iterator and reads current values from its snapshot of keys. Extension inventory and transport recovery remain open. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Coco/R supports initialized Number declarations in a script-level `for` header and multiple steps separated by commas. The variables remain visible after the loop. General AS3 semantics, multi-file linking, assets, conditional breakpoints and named FIR locals remain open. [FIR](../../fir/v1/doc/fir1_abc.md) · [Debugger](AVM2_SOURCE_DEBUG.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Source-built SWF 9 tests enter native code on all six Linux architectures. The paired test checks table transfer, live cells, cancellation and reopening over both transports. Independent bitmap and interface tests add reference traces. A broader corpus and host integration remain open. [Test sources](../tests/fixtures/avm2/README.md) |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2129

The Flex movies compare click sequences, pixel bytes, class and interface
membership and typed exceptions. The Coco/R film verifies two initialized
loop variables, comma-separated steps, `continue` and source debugging.
The paired fixture preserves ordinary values, aliases, a cycle and live
`Ref` alongside a Table in the worker graph.
[Test sources](../tests/fixtures/avm2/README.md) · [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

The acceptance run used native Linux x86-64 and five Linux targets under
QEMU. It verified machine-code entry and equal traces with Flex optimization
on and off. Source debugging checked seven stops with the Coco/R movie. The
paired test passed in 12 configurations across three FlashVM architectures,
two engines and two transports. The x86, ARMv7 and RV32 runtime builds
ran with StyxRPC disabled.
[Input test](../tests/avm2_input.cpp) · [Pixel test](../tests/avm2_bitmaps.cpp) · [Debug test](../tests/avm2_source_debug.cpp)

The independently authored Ruffle `bitmapdata_getpixels` and
`superinterface_instanceof` fixtures match their recorded traces. The
`bitmapdata_setpixels` trace exposes a remaining difference when reading
channels with fractional alpha. FlashVM's shared BitmapData uses straight
RGBA. [Independent pixel-read fixture](https://github.com/ruffle-rs/ruffle/tree/18ed5e1e6964f9e937927787b57e917816e36dc2/tests/tests/swfs/avm2/bitmapdata_getpixels) · [Independent interfaces fixture](https://github.com/ruffle-rs/ruffle/tree/18ed5e1e6964f9e937927787b57e917816e36dc2/tests/tests/swfs/avm2/superinterface_instanceof) · [Independent pixel-write fixture](https://github.com/ruffle-rs/ruffle/tree/18ed5e1e6964f9e937927787b57e917816e36dc2/tests/tests/swfs/avm2/bitmapdata_setpixels)

On Linux x86-64, a 40 × 40 bitmap written 12 times took a median of
5.10 ms through `setPixels` and 43.30 ms through the AS3 per-pixel loop.
Each of the 16 paired samples launches the same headless harness, executes
the interpreter and JIT, and verifies the result. The times include
startup and compilation within that harness.
[Benchmark source](../tests/fixtures/avm2/bench/PixelsBench.as)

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
| `InteractiveObject.doubleClickEnabled`, `MouseEvent.DOUBLE_CLICK` | Default, opt-in, target identity, event order and bubbling | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.getPixels`, `BitmapData.setPixels` | Clipping, ARGB, ByteArray cursor and endian, EOFError and rendered pixels | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `ByteArray`, `IDataInput`, authored classes and interfaces | Class tests, interface membership, typed cast and TypeError | [PrototypeMovie.as](../tests/fixtures/avm2/demo/PrototypeMovie.as) |

## ABC instructions

The table follows the [decoder](../src/avm2/instruction_decode.cpp), the
[opcode definitions](../src/avm2/opcodes.hpp) and the [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Verified methods use shared execution semantics in the interpreter and JIT.

| Group | Covered | Open |
| --- | --- | --- |
| Stack, registers, numbers and branches | Constants, local registers, `kill`, numeric and bitwise operations, `if*`, `jump`, `lookupswitch`. [Scalar tests](../tests/avm2_scalar.cpp) | Verifier type and branch join conformance. |
| Scope, properties and enumeration | `pushscope`, `getscopeobject`, `getouterscope`, fixed slots, public `MultinameL` get/set/delete, `hasnext2`, `nextname`, `nextvalue`. [Property tests](../tests/avm2_worker_values.cpp) | `pushwith`, runtime qualified names and namespaces. |
| Calls and types | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `instanceof`, `istype`, `astype`. [Classes and interfaces](AVM2_INHERITANCE.md) | `callmethod`, coverage of builtin classes and explicit prototype objects. |
| Exceptions and E4X | `throw`, `newcatch`, typed handlers, `getdescendants`, `checkfilter`, XML escaping. [Handler tests](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.md) | `dxns`, `dxnslate`, E4X predicate scopes, child mutation and additional handler scope checks. |
| Debug data | Embedded files, lines and local declarations in `debugfile`, `debugline` and `debug`. [Breakpoint test](../tests/avm2_source_debug.cpp) | Local names from the source compiler, conditional breakpoints and Flash Player comparison. |
