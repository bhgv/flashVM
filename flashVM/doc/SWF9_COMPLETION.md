# SWF 9 completion plan

[Русский](SWF9_COMPLETION.ru.md) · [Delivered features](AVM2_ROADMAP.md)

The goal is playback of Flash Player 9 content with AVM1 and AVM2, JIT on all
six architectures, FlashVM extension parity and AS3 builds from Dis IDE.

| Stage | Work | Completion check | v0.2140 |
| --- | --- | --- | --- |
| 0. Compatibility matrix | Map SWF 9 tags, ABC instructions and Player 9 APIs to implementation and tests. Record modes and limitations per row. Track host APIs and AVM1 extensions. | Every feature has a test built from source or a link to a specific open task. | Added coverage for inherited display members and Flex art in the native project. |
| 1. Timeline and events | Complete scenes and labels, navigation across scenes, propagation, Stage, object lifetime, frame events and input. Preserve authored masks and depths. | A movie with nested timelines checks seeks, labels, frame order, insertion and removal, listener priority and input against a reference trace. | An inherited frame method runs once after a named-scene seek. A SWC sprite retains its two-frame timeline. |
| 2. Display and assets | Expose native transforms, masks, hit testing, Bitmap/BitmapData, text and fonts, filters, audio and video to AS3. Complete Loader for SWF and images, including progress, errors and unload. | Flex and authoring-format fixtures validate pixels, audio, loading order and resource release. | An embedded bitmap fill survives character ID relocation and draws the expected pixels. Loader replays the combined project. |
| 3. ABC and Player 9 libraries | Close opcode and verifier gaps, including branch joins and exception scopes. Complete built-ins and E4X, ApplicationDomain, timers, events, networking and storage against the Player 9 matrix. | Reference tests compare results, exceptions and side effects. Valid methods behave identically in both engines. Invalid ABC reports a load-time diagnostic. | Typed Class storage and is/as tests recognize class objects. An eager script constructs an already bound SWC sprite. |
| 4. AVM1 extensions in AVM2 | Review the extension APIs. Complete class slot capture in `Async.run`, live `Ref` to supported cells, lifetimes and access rules. Reuse UniBus/StyxRPC, resource handles, GC and transport. | AS3 and Limbo both act as client and provider over sockets and TCP. Check tables, channels, locks, references, value transfer, cancellation and reconnection where supported. Builds without StyxRPC retain local APIs. | An inherited AS3 method starts the live-cell fixture. Socket and TCP cover 15 arguments, four live references, cancellation and channel reopening. |
| 5. Compiler and Dis IDE | Extend the Coco/R parser with an AST, semantic analysis and ABC emission. Link sources, SWCs and assets into SWF 9, generate source locations and connect IDE build and run. | A multi-module project builds from source, runs in both modes and supports source breakpoints and stepping. A build error produces an editor diagnostic and halts launch. | Build and Debug link authored display superclasses and Flex resources. A breakpoint in an override reaches the correct source. |
| 6. Acceptance and release | Run the [port matrix](AVM2_ROADMAP.md#7-swf-9-acceptance-and-performance), SWF 9 with AVM1 and AVM2 and third-party movie sources. Measure startup, timeline, debugging and GC cost. Check profiles with and without StyxRPC. | Report results for x86, x86‑64, ARMv7, ARM64, RV32 and RV64, including actual native entries and open discrepancies for each profile. | Playback, source debugging, Loader and media pass on six Linux architectures. The inherited StyxRPC entry passes twelve socket/TCP runs on the three 64-bit ports. |

Stages 1 and 3 establish execution order. Stage 2 depends on that order for
events and resource release. Stage 4 uses the same object lifetime model.
Flex can build reference movies for stages 1–4 while stage 5 adds ABC emission.
Stage 6 checks the combined result.

## Current series · v0.2140

Coco/R resolves an authored display superclass from copied source snapshots.
The constructor chain, inherited Number fields, virtual call, private names
and bound frame method are exercised in one native SWF 9 project.

SWL links lazy Flex ABC and its supported resource dictionary into SWLP1.
The artifact retains a sprite with a bitmap fill after relocation around
the authored character IDs. The same project exercises Class coercion,
the preview debugger and Loader.

The interpreter and native JIT run the project on x86, x86‑64, ARMv7, ARM64,
RV32 and RV64. An inherited AS3 method starts the StyxRPC live-cell exchange
over socket and TCP on x86‑64, ARM64 and RV64.

General AS3 classes and interfaces in the native compiler, constructor
arguments, more SWC asset kinds, Player 9 API and opcode conformance,
full extension parity and performance acceptance remain open.

[Build the fixtures](../tests/fixtures/avm2/README.md#native-inheritance-and-embedded-flex-art) · [Compiler contract](../../ide/COMPILER-SERVICE.md#as3-projects) · [SWC linker](../../linker/swl_link_swc_project.md)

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
| `XMLList.(predicate)`, `with` | Attribute and child predicates, node identity and closure scope | [FilterProject.as](../tests/fixtures/avm2/demo/FilterProject.as) |
| `ByteArray`, `IDataInput`, authored classes and interfaces | Class tests, interface membership, typed cast and TypeError | [PrototypeMovie.as](../tests/fixtures/avm2/demo/PrototypeMovie.as) |
| `Class`, `SymbolClass`, `BitmapData.draw` | A typed Flex asset class constructs a two-frame sprite and preserves its relocated bitmap fill | [assetScore.as](../tests/fixtures/avm2/project/swc-art/art/assetScore.as) |

## ABC instructions

The table follows the [decoder](../src/avm2/instruction_decode.cpp), the
[opcode definitions](../src/avm2/opcodes.hpp) and the [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf).
Verified methods use shared execution semantics in the interpreter and JIT.

| Group | Covered | Open |
| --- | --- | --- |
| Stack, registers, numbers and branches | Constants, local registers, `kill`, numeric and bitwise operations, `if*`, `jump`, `lookupswitch`. [Scalar tests](../tests/avm2_scalar.cpp) | Verifier type and branch join conformance. |
| Scope, properties and enumeration | `pushscope`, `pushwith`, `getscopeobject`, `getouterscope`, fixed slots, public `MultinameL` get/set/delete, `hasnext2`, `nextname`, `nextvalue`. [Property tests](../tests/avm2_worker_values.cpp) | Runtime qualified names and namespaces. |
| Calls and types | `call`, `callstatic`, `callproperty`, `callpropvoid`, `callsuper`, `construct*`, `newfunction`, `newactivation`, `newclass`, `instanceof`, `istype`, `astype`. [Classes and interfaces](AVM2_INHERITANCE.md) | `callmethod`, coverage of builtin classes and explicit prototype objects. |
| Exceptions and E4X | `throw`, `newcatch`, typed handlers, `getdescendants`, `checkfilter`, XML predicates, XML escaping. [Handler tests](../tests/avm2_exceptions.cpp) · [XML](AVM2_XML.md) | `dxns`, `dxnslate`, qualified predicates, child mutation and additional handler scope checks. |
| Debug data | Embedded files, lines and local declarations in `debugfile`, `debugline` and `debug`. [Breakpoint test](../tests/avm2_source_debug.cpp) | Local names from the source compiler, conditional breakpoints and Flash Player comparison. |
