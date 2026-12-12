# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2128 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The Player 9 catalog adds a package baseline to the tag and ABC inventories. Member-level coverage and the extension inventory remain open. [Tags](AVM2_SWF9_TAGS.md) · [API](#player-9-api-inventory) · [ABC](#abc-instructions) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | `rollOver` and `rollOut` follow the nested hit path. A transition between children leaves common ancestors in place. Precise seek ordering, double-click and IME remain open. [Events](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | AS3 can construct all nine Player 9 filter types. Tests cover typed properties, copies, scene storage and selected rendered pixels. Remaining work includes pixel conformance across filter parameters, LoaderContext, Sound, NetStream and text APIs. [Display](AVM2_BITMAP_TIMER.md#filters) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | ABC `checkfilter` accepts XML and XMLList and raises TypeError #1123 for other values. E4X adds deep copies and tree queries. E4X namespaces, predicates and child mutation, verifier joins, domains, networking and storage remain open. [E4X](AVM2_XML.md) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | Channel, Async, Task, Mutex and Table methods can be extracted as bound functions. The paired test carries 12 mixed arguments, writes three independent cells, cancels a remote receive and reopens the named channel in the same session. Extension inventory and transport recovery remain open. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Scalar Coco/R builds lower right-associative `?:` for Number expressions. Both branches retain source positions. General AS3 semantics, multi-file linking, assets, conditional breakpoints and named FIR locals remain open. [FIR](../../fir/v1/doc/fir1_abc.md) · [Debugger](AVM2_SOURCE_DEBUG.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | The new source-built films run in the interpreter and native code on all six Linux architectures. Paired channel, live cells, cancellation and channel reopening run on x86-64, ARM64 and RV64 over a socket pair and TCP. Independent movie corpus, host integration and performance acceptance remain open. [Test sources](../tests/fixtures/avm2/README.md) |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2128

The Flex movies check nested hover transitions, native filter copies and
pixels, and E4X queries. The raw ABC test covers `checkfilter` in both engines.
The Coco/R film checks nested conditional expressions, the branch for NaN
and stepping through the Dis IDE guest. The paired fixture combines bound
extension methods, ordinary values and live `Ref`.
[Test sources](../tests/fixtures/avm2/README.md) · [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

The acceptance run used native Linux x86-64 and five Linux targets under
QEMU. On each architecture the JIT recorded 18 native entries for the
roll fixture, 7 for filters and 4 for XML, per Flex build. Source debugging
stopped at seven locations in each engine with the Coco/R movie. The
paired test passed in 12 configurations across three FlashVM architectures,
two engines and two transports. The x86, ARMv7 and RV32 runtime builds
ran with StyxRPC disabled.
[Roll test](../tests/avm2_input.cpp) · [Pixel test](../tests/avm2_bitmaps.cpp) · [Debug test](../tests/avm2_source_debug.cpp)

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

## ABC instructions

The table follows the [decoder](../src/avm2/instruction_decode.cpp), the
[opcode definitions](../src/avm2/opcodes.hpp) and the [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Verified methods use shared execution semantics in the interpreter and JIT.

| Group | Covered | Open |
| --- | --- | --- |
| Stack, registers, numbers and branches | Constants, local registers, `kill`, numeric and bitwise operations, `if*`, `jump`, `lookupswitch`. [Scalar tests](../tests/avm2_scalar.cpp) | Verifier type and branch join conformance. |
| Scope, properties and enumeration | `pushscope`, `getscopeobject`, `getouterscope`, fixed slots, public `MultinameL` get/set/delete, `hasnext2`, `nextname`, `nextvalue`. [Property tests](../tests/avm2_worker_values.cpp) | `pushwith`, runtime qualified names and namespaces. |
| Calls and types | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `istype`, `astype`. [Classes and interfaces](AVM2_INHERITANCE.md) | `callmethod`, `instanceof`, coverage of builtin classes and prototype semantics. |
| Exceptions and E4X | `throw`, `newcatch`, typed handlers, `getdescendants`, `checkfilter`, XML escaping. [Handler tests](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.md) | `dxns`, `dxnslate`, E4X predicate scopes, child mutation and additional handler scope checks. |
| Debug data | Embedded files, lines and local declarations in `debugfile`, `debugline` and `debug`. [Breakpoint test](../tests/avm2_source_debug.cpp) | Local names from the source compiler, conditional breakpoints and Flash Player comparison. |
