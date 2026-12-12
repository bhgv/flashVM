# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2120 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | The container profile and ABC checks are documented. The complete tag and API inventory remains open. [Profile](SWF_DOCUMENT_METADATA.md#abc-container) |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | Scenes, frame control, Stage, `RESIZE` and script event phases are available. Automatic insertion/removal events and input remain open. [Behaviour](AVM2_SCENES_EVENTS.md) |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | The display list and Graphics are available. The profile admits native bitmap, text, font and morph tags. Script APIs for these assets and media remain open. [Behaviour](AVM2_SCENES_EVENTS.md#authored-assets) |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | Instruction boundaries, stacks, handlers and supported types are checked, including Scene, FrameLabel, Stage and EventDispatcher. Remaining verifier and library coverage is open. [ABC profile](SWF_DOCUMENT_METADATA.md#abc-container) |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | Twelve paired FlashVM and DisVM checks passed across sockets and TCP. Worker capture of class statics and the complete set of addressable `Ref` cells remain open. [Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | All nine Coco/R syntax checks passed. ABC generation, linking and AS3 source debugging from the IDE remain open. [Frontend](../../compiler/as3/README.md) |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Scenes, frame scripts and Stage ran in both engines on six architectures. Full SWF 9 acceptance across external films and ports remains open. |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2120

- Stage 1. Named scenes and frame labels use the native timeline. Stage
  reflects the host viewport. Script events run through capture, target
  and bubble phases. Input and insertion and removal events remain open.
  [Reference](AVM2_SCENES_EVENTS.md)
- Stage 2. The decoder admits native bitmap, text, font and morph tags.
  The bitmap test compares rendered pixels and rejects a missing reference.
  [Regression](../tests/avm2_authored_bitmap.cpp)
- Stage 6. Scenes, Stage and frame callbacks were checked on x86‑64 and
  under QEMU on the other five architectures. Interpreter and JIT traces
  agreed with native entries and no interpreter fallback in JIT mode.
  [Build the tests](../tests/fixtures/avm2/README.md#scenes-and-events)
