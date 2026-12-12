# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2122 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The container profile and ABC checks are documented. The complete tag and API inventory remains open. [Profile](SWF_DOCUMENT_METADATA.md#abc-container) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | Scenes, frame control, Stage, `RESIZE` and script event phases are available. Typed pointer and keyboard input and lifecycle events for script edits, authored frames and Loader are available. Exact seek ordering and further input events remain open. [Behaviour](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | Bitmap, BitmapData pixel operations, bitmap fill, coordinate transforms, bounds and hit tests are exposed to AS3. Script text, filters, media and image Loader remain open. [Display and bitmap APIs](AVM2_BITMAP_TIMER.md) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | The existing verifier covers supported ABC, stacks and handlers. Timer, TimerEvent and the timer functions now use the owner scheduler. The remaining verifier, E4X, networking and storage coverage is open. [Timers](AVM2_BITMAP_TIMER.md#timer-and-deferred-callbacks) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | The paired test retains an imported Ref across setTimeout and Async.post. The hosted FlashVM player runs the paired cases on x86-64, ARM64 and RV64. Worker capture of class statics and additional addressable Ref cells remain open. [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | All nine Coco/R syntax checks passed. The parser accepts the bitmap, timer and paired callback sources. ABC generation, linking and AS3 source debugging from the IDE remain open. [Frontend](../../compiler/as3/README.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Bitmaps, timers, input, display lifetime and Loader ran in both engines on all six architectures. Full SWF 9 acceptance across external movies and ports remains open. |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2122

- The bitmap and timer movies were built with both Flex optimization settings.
  Their traces and rendered pixels matched in the interpreter and in the
  machine code on native x86-64 and five QEMU targets. Each bitmap run had 8
  native entries and each timer run had 9, with zero fallback.
  The input, lifecycle and VFS Loader cases also passed.
  [Fixture sources](../tests/fixtures/avm2/README.md#bitmaps-and-timers)
- The 36 paired checks ran a native x86-64 DisVM against three FlashVM
  players. ARM64 and RV64 ran under QEMU with the hosted StyxRPC bridge
  linked into the player. Both modes and both transports completed.
  The x86, ARMv7 and RV32 runtime cases used the local profile without the
  hosted bridge.
  [Paired cases](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)
- The QEMU raster checks used an optimized Zig build. The checked,
  unoptimized Zig build traps on a signed shift inside the bundled AGG
  scanline renderer. The native suite also reproduces three existing
  gradient-quality failures.
