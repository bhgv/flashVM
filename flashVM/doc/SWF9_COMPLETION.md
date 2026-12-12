# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2123 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | AVM2 tag admission is mapped to implementation and checks. The complete opcode and API matrices remain open. [SWF 9 container](AVM2_SWF9_TAGS.md) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | Typed, bubbling events follow changes to `Stage.focus`. Exact seek order, automatic focus, IME and further input events remain open. [Events](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | Bitmap/BitmapData, native transforms and a subset of TextField and TextFormat use the native renderer. Further text APIs, filters, audio/video and image Loader remain open. [AS3 text](AVM2_TEXT_REFLECTION.md) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | Timers, class lookup and qualified class and superclass names are available. Verifier gaps, E4X, broader domain semantics, networking and storage remain open. [Reflection](AVM2_TEXT_REFLECTION.md) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | `Async.run` can invoke a static method with a scalar class snapshot and a live Ref. More addressable cells, nested live references, cancellation and reconnection coverage remain open. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Coco/R records a declaration tree with byte ranges. SWL packages compiled ABC as FWS/CWS 9. Type analysis, ABC emission, SWC and assets, and the IDE build and debugging pipeline remain open. [Frontend](../../compiler/as3/README.md) · [SWL](../../linker/swl_link_abc_movie.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Text, focus, graphics, bitmaps, timers and workers passed in both engines on six architectures. Acceptance against independent films, target integrations and performance remains open. |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2123

- Native x86-64 and five QEMU targets (x86, ARMv7, ARM64, RV32 and RV64) ran both Flex optimization variants. Traces and pixels agreed in both engines. The text test recorded three native entries and the input test 28 per JIT run. [Fixture sources](../tests/fixtures/avm2/README.md)
- The AGG coverage change passed the graphics and bitmap tests with checked, unoptimized Zig on QEMU x86. Three gradient checks now use the documented width of `normal` strokes under unequal axes. [Stroke width](SCRIPT_STROKE_STYLES.md#stroke-width-after-a-transform)
- All 36 paired checks completed with x86-64, ARM64 and RV64 FlashVM players in both modes over sockets and TCP. DisVM ran on native x86-64. [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)
- Ten Coco/R and six SWL tests passed. A Flex ABC packaged into FWS and CWS by SWL passed the glyph and trace check on x86-64.
