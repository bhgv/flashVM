# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2134 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | Added source checks for hit areas, display transforms, E4X equality and the post-test loop. |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | `Sprite.hitArea` gives pointer events independent geometry that can move, stay hidden or be cleared. |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | Bound `DisplayObject.transform` to native 2D matrices, colors and bounds. Stage quality and media remain open. |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | Added E4X content equality, namespace-aware element and attribute matching and `contains`. Qualified lookup, predicates and verifier gaps remain open. |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | Qualified names reflect Channel, Mutex, Table, Ref, Async, Task and TaskResult. `in` recognizes their supported native fields. |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Coco/R emits braced `do…while` with `break`, `continue` and a breakpoint on the tail condition. Module linking remains open. |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Both engines on six Linux architectures, an independent XML trace, source debugging and paired StyxRPC sessions. |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2134

`Sprite.hitArea` uses the referenced Sprite's shape to select a pointer
target. `Transform` keeps a live binding to a display node and returns
independent geometry snapshots. E4X loose equality compares XML content
and uses the namespace URI when comparing element and attribute names.

AS3 reflection identifies native extension resources across worker
boundaries. The paired fixture checks their fields with `in` and transfers
15 arguments, including four independent live references. The scalar
Coco/R frontend compiles `do…while` and emits the source location of its
condition for Dis IDE.

The Linux matrix runs the interpreter and checks native JIT entries on
x86, x86‑64, ARMv7, ARM64, RV32 and RV64. It exercises Flex builds with
and without optimization, a reference trace with 66 `contains` cases,
and source breakpoints in compiled code. Paired StyxRPC uses socket and TCP
transports on x86‑64, ARM64 and RV64.

[Events](AVM2_SCENES_EVENTS.md) · [Geometry](AVM2_BITMAP_TIMER.md#geometry) · [XML reference](https://github.com/ruffle-rs/ruffle/tree/18ed5e1e6964f9e937927787b57e917816e36dc2/tests/tests/swfs/avm2/xml_contains)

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
| `BitmapData.compare` | Equality, dimension codes, RGB and alpha differences, null and disposed input | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.hasSimpleContent`, `XMLList.hasComplexContent` | Nodes, attributes, empty, singleton and multi-item lists | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Event.clone` | MouseEvent payload, local coordinates and clean dispatch state | [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `BitmapData.hitTest` | Point, rectangle, Bitmap and BitmapData, clipping and alpha thresholds | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.text`, `XMLList.text` | Text and CDATA order, parent identity and an empty result | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `MovieClip.enabled` | Default value, excluded custom Tab index and mouse event delivery | [TabMovie.as](../tests/fixtures/avm2/demo/TabMovie.as) · [DoubleClickMovie.as](../tests/fixtures/avm2/demo/DoubleClickMovie.as) |
| `ColorTransform`, `BitmapData.colorTransform` | Typed construction, concatenation, RGB, clipped rectangles and alpha | [BitmapsMovie.as](../tests/fixtures/avm2/demo/BitmapsMovie.as) |
| `XML.child`, `XMLList.child`, `for...in`, `for each...in` | Indices, attribute names, numeric keys and node identity | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
| `Sprite.hitArea` | Hidden moving hit geometry, target-local coordinates and reset | [HitAreaMovie.as](../tests/fixtures/avm2/demo/HitAreaMovie.as) |
| `DisplayObject.transform`, `Transform` | Local and concatenated snapshots, assignment, pixel bounds and null operand | [TransformMovie.as](../tests/fixtures/avm2/demo/TransformMovie.as) |
| `XML.contains`, `XMLList.contains`, `==` | Namespace URI, attribute order, comparisons with primitive values and ordered lists | [XmlMovie.as](../tests/fixtures/avm2/demo/XmlMovie.as) |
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
