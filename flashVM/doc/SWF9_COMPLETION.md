# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2124 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The SWF 9 tag table covers native media and remaining tag gaps. Full ABC opcode and Player 9 API inventories remain open. [Container](AVM2_SWF9_TAGS.md) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | Authored timeline audio can start and stop with the playhead. Typed focus events remain available. Seek ordering, automatic focus traversal, IME and further input events remain open. [Events](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | The native importer plays authored PCM and ScreenVideo in SWF 9. Text and bitmaps use the native renderer. Filters, AS3 Sound and NetStream, additional text APIs and image Loader remain open. [Media test](../tests/avm2_media.cpp) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | E4X supports read-only XML and XMLList selection, literal interpolation and serialization. Mutation, namespace resolution, filters, verifier coverage, domain semantics, networking and storage remain open. [E4X](AVM2_XML.md) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | A package slot, static field and direct argument can carry the same live Ref into a worker. Tests verify the lease and its write over both transports. Nested live references, cancellation and reconnection coverage remain open. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | The scalar Coco/R and FIR path emits ABC. SWL produces FWS or CWS 9 and Dis IDE routes AS3 Run to the new target. The full-language semantic frontend, multi-file linking, assets and source-level AVM2 debugging remain open. [FIR](../../fir/v1/doc/fir1_abc.md) · [IDE compiler service](../../ide/COMPILER-SERVICE.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | E4X, authored media and newly built SWF 9 ran in both engines on all six architectures. Independent movie corpus, host integration and performance acceptance remain open. [Test sources](../tests/fixtures/avm2/README.md) |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2124

- Native x86-64 and QEMU x86, ARMv7, ARM64, RV32 and RV64 agreed on PCM samples, ScreenVideo pixels and E4X traces. Both Flex variants recorded four native entries per E4X JIT run. Each generated scalar or branching movie recorded one.
- Socket and TCP each passed in both modes with three FlashVM players. The 12 checks used native x86-64 DisVM and x86-64, ARM64 and RV64 FlashVM.
- Both DisVM execution modes called the native compiler and returned CWS 9. Its movies also ran in both FlashVM modes. The desktop and compiler bridge modules built. GUI launch and ABC source debugging remain to be verified.
