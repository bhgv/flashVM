# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2127 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The tag table and ABC instruction inventory now document implemented families and known gaps. The exhaustive Player 9 API and extension inventories remain open. [Tags](AVM2_SWF9_TAGS.md) · [ABC](#abc-instructions) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | Mouse presses choose focus on the native hit path. `MOUSE_FOCUS_CHANGE` can veto or redirect the transition. Precise seek ordering, roll events, double-click and IME remain open. [Events](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | `BlurFilter` and `ColorMatrixFilter` work with `DisplayObject.filters`, `cacheAsBitmap`, `BitmapData.applyFilter` and `generateFilterRect`. The tests compare rendered pixels and detached filter copies. More filter classes, LoaderContext, Sound, NetStream and text APIs remain open. [Display](AVM2_BITMAP_TIMER.md#filters) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | `parseInt`, `parseFloat`, `isNaN` and `isFinite` have AS3 coercions and can be stored as functions. ABC preserves named register records from Flex and accepts unnamed methods with an empty string pool. E4X namespaces and child mutation, verifier coverage, domain semantics, networking and storage remain open. [Number functions](../src/avm2/global_number.cpp) · [E4X](AVM2_XML.md) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | Channel methods can be read as bound `Function` values. The paired test calls detached `send` and `recv`, carries 12 ordinary and live arguments across the worker boundary, writes three independent cells and cancels a remote receive. Extension inventory and reconnect coverage remain open. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Scalar Coco/R builds add counted `for`, postfix updates, and keep source positions. Named ABC registers appear in live frames, including a suspended caller. General AS3 semantics, multi-file linking, assets, conditional breakpoints and named FIR locals remain open. [FIR](../../fir/v1/doc/fir1_abc.md) · [Debugger](AVM2_SOURCE_DEBUG.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | The new source-built films run in the interpreter and native code on all six Linux architectures. Paired channel, live cells and cancellation run on x86-64, ARM64 and RV64 over a socket pair and TCP. Independent movie corpus, host integration and performance acceptance remain open. [Test sources](../tests/fixtures/avm2/README.md) |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2127

The Flex movies verify pointer focus and veto, filter pixels, numeric
conversion and named locals. The Coco/R film checks both `for` forms,
`continue`, `break` and debugging through the Dis IDE guest. The paired
fixture uses bound channel methods alongside ordinary values and live `Ref`.
[Test sources](../tests/fixtures/avm2/README.md) · [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

## ABC instructions

The table follows the [decoder](../src/avm2/instruction_decode.cpp), the
[opcode definitions](../src/avm2/opcodes.hpp) and the [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Verified methods use shared execution semantics in the interpreter and JIT.

| Group | Covered | Open |
| --- | --- | --- |
| Stack, registers, numbers and branches | Constants, local registers, `kill`, numeric and bitwise operations, `if*`, `jump`, `lookupswitch`. [Scalar tests](../tests/avm2_scalar.cpp) | Verifier type and branch join conformance. |
| Scope, properties and enumeration | `pushscope`, `getscopeobject`, `getouterscope`, fixed slots, public `MultinameL` get/set/delete, `hasnext2`, `nextname`, `nextvalue`. [Property tests](../tests/avm2_worker_values.cpp) | `pushwith`, runtime qualified names and namespaces. |
| Calls and types | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `istype`, `astype`. [Classes and interfaces](AVM2_INHERITANCE.md) | `callmethod`, `instanceof`, coverage of builtin classes and prototype semantics. |
| Exceptions and E4X | `throw`, `newcatch`, typed handlers, `getdescendants`, XML escaping. [Handler tests](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.md) | `dxns`, `dxnslate`, `checkfilter`, child mutation and additional handler scope checks. |
| Debug data | Embedded files, lines and local declarations in `debugfile`, `debugline` and `debug`. [Breakpoint test](../tests/avm2_source_debug.cpp) | Local names from the source compiler, conditional breakpoints and Flash Player comparison. |
