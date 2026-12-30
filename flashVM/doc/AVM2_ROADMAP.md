# SWF 9, AVM2 and AS3 roadmap

[Русский](AVM2_ROADMAP.ru.md) · [Main FlashVM roadmap](ROADMAP.md) · [Current ABC profile](SWF_DOCUMENT_METADATA.md#abc-container)

[Current release checklist for SWF 9, AVM2 and AS3](SWF9_COMPLETION.md#remaining-work-in-order).
The stages below record implementation history and earlier acceptance targets.

The goal is to play ordinary AS3 SWF 9 movies, build and debug them in Dis IDE, and make FlashVM extensions available from AS3. AS3 is the source language, ABC is the bytecode format, and AVM2 executes it. Player compatibility and extension parity have separate acceptance criteria. Each stage reuses FlashVM values and GC, the SWF timeline and renderer, and existing native resources and host services. [SWF 9 specification](https://www.mobilefish.com/download/flash/swf_file_format_spec_v9.pdf) · [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf)

The [v0.2231 completion view](SWF9_COMPLETION.md#v02231) records native event
inheritance in playback and Dis IDE builds, virtual redispatch and the
updated Player 9 behavior matrix.

[v0.2237](SWF9_COMPLETION.md#v02237) advances VFS data loading and native
drawing with independent corner radii. Build and Debug accept calls through
a local object's property chain.

## Starting point

| Area | Verified in v0.2067 |
| --- | --- |
| SWF 9 with AS1/AS2 | FWS and CWS loading and AVM1 frame actions. |
| SWF 9 with AS3 | Per-movie domains with eager and lazy scripts, named methods and slots shared across ABC blocks, scalar signatures, optional parameters, recursion and `trace`. Flex document constructors can resolve definitions in other scripts and ABC blocks. |
| Mixed playback | A parent and a loaded SWF can use different VMs. The Styx VFS loader can replace AVM2 on the same clip, and unloading releases its domain through the collector. |
| Linked symbols | `SymbolClass` binds `DefineSprite` resources to classes with a `Sprite` or `MovieClip` native ancestor. Timeline placement and script construction use the same dictionary. Each instance keeps its own typed fields. |
| Authored inheritance | A class can extend another authored class across ABC blocks. Ordinary and display objects have fixed fields, protected virtual calls, accessors and authored reference types. |
| AS3 Loader | SWFs load through the VFS with `open`, `progress`, `init`, `complete`, `ioError` and `unload` on `LoaderInfo`. Bound methods run through the existing interpreter or JIT. |
| Execution and GC | Verified AVM2 methods use the existing JIT emitters and the same C ABI instruction handlers as the interpreter. Both modes use FlashVM's background collector. |
| Extensions | `flashvm.Channel`, `flashvm.Mutex` and `flashvm.Table` use the existing resources. A private StyxRPC channel has been exercised through two handles enrolled by token. Basic ABC execution, typed members, Table and Mutex were also tested without StyxRPC. |
| Source build | The AS3 frontend checks syntax. ABC generation is pending. |

[ABC regression](../tests/avm2_abc.cpp) · [Types and script traits](../tests/avm2_script_traits.cpp) · [Private StyxRPC channel](../tests/avm2_styx_channels.cpp) · [AS3 frontend](../../compiler/as3/README.md)

## 1. First document class

**Delivered in v0.2063.** `SymbolClass` resolves the first-frame document
class in ABC. Its static initializer runs before the existing timeline root
receives the instance constructor. The original Flash Player 9 files built
with Apache Flex exercise the `MovieClip` and `Sprite` bases, lazy startup,
expected trace, frame loops, reload, missing class rejection and an uncaught
constructor exception. [Flex fixtures](../tests/fixtures/avm2/README.md)

The document, recursive-call and background GC tests passed on Linux x86-64
and in QEMU Linux userspace on x86, ARMv7, ARM64, RV32 and RV64. The document
test checks actual native entries alongside interpreter results.
[Cross-build and run](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)


## 2. ABC and SWF loading within a session

**In v0.2064**, each loaded movie has independent ABC and script state. The
tests cover eager and lazy startup, package-internal names, private name
identity, recursive initialization, unloaded domains, and definitions declared
on a later frame. Both layouts emitted by Flex start in the interpreter and JIT.
An AVM1 timeline loads and replaces those SWFs through the existing Styx movie
loader and a mounted memory filesystem. A malformed replacement leaves the
current clip intact. [Domain tests](../tests/avm2_movie_domains.cpp) ·
[VFS playback](../tests/styxrpc/avm2-movies.c)

**In v0.2065**, nonzero `SymbolClass` entries bind sprite definitions to
authored classes. Two timeline placements and a script construction share the
library timeline and start with independent instance fields. An instance method
can update its own fields. Tests also move a clip, replace another one, and keep
a removed display child alive through an instance field. [Linked-symbol tests](../tests/avm2_linked_symbols.cpp) ·
[Flex source and build commands](../tests/fixtures/avm2/README.md)

**In v0.2066**, AS3 `Loader` imports a separate child from a complete VFS
buffer. Tests cover a relative request from the child, errors and recovery,
superseding a queued request, cancelling during `open`, unloading and replacing
the canonical root. Pending loads from a retired domain or its loaded descendants
are cancelled. [Loader API](AVM2_SWF_LOADER.md) · [Memory VFS test](../tests/avm2_loader.cpp)

Loader also accepts SWF and images from `loadBytes` with the default or
null context. Extend coverage to the other LoaderContext options, and
exercise subscription and task teardown alongside stages 4 and 5.
[Loader API and memory fixtures](AVM2_SWF_LOADER.md)

## 3. Language semantics and bytecode verification

**In v0.2067**, Flex films exercise constructor chains and virtual and base
calls across classes. Both accessors can be overridden independently. Authored
types work in fixed fields, signatures, coercions and membership tests. The
same code runs as a document, in ordinary objects and on a symbol placed
by the timeline. An invalid hierarchy is rejected before the film changes.
[Inheritance profile](AVM2_INHERITANCE.md) · [Flex playback test](../tests/avm2_inheritance.cpp)

**In v0.2086**, `newfunction` captures lexical scopes, and `newactivation`
allocates shared typed slots for captured locals. Both `call` and static-name
property calls accept these `Function` values. Extracted methods retain their
receiver. Slot and QName access share the same managed storage and work budget
in the interpreter and JIT. [Closure test](../tests/avm2_closures.cpp)

**In v0.2089**, `newarray` and `newobject` build native data literals.
Typed `Array` values use the native Array representation. Public
`MultinameL` reads and writes accept runtime keys on native data objects.
The verifier rejects an operand underflow in a literal and a member access
whose stack shape disagrees with its runtime key.
[ABC regression](../tests/avm2_abc.cpp) · [Data and worker regression](../tests/avm2_worker_values.cpp)

**In v0.2090**, scalar arithmetic includes division and remainder, signed
and unsigned shifts, bitwise operations and increments of locals. The
interpreter and JIT share the comparison rules for values and all binary
conditional branches. Tests cover unordered comparisons with NaN, counted
strings and both edges of each branch. The verifier checks binary operand
depth, branch boundaries and local indices. The paired StyxRPC test writes
a division result through an imported live cell and reads it in DisVM.
[Paired test](../../lib/styxrpc/tests/flashvm/avm2_cells.py) · [Scalar ABC regression](../tests/avm2_scalar.cpp) · [Opcode IDs](../src/avm2/opcodes.hpp)

**In v0.2095**, authored interfaces link across ABC blocks. Interface
inheritance, method and accessor signatures, virtual dispatch, `is`,
`as` and typed coercion share the verified class plan. Both Flex layouts
enter machine code on all six tested Linux ABIs.
[Interface profile](AVM2_INHERITANCE.md#interfaces) · [Playback test](../tests/avm2_interfaces.cpp)

**In v0.2096**, SWF 9 movies use typed and wildcard `catch`, nested
`finally`, `switch`, and the AS3 `Error` class. Handler entry restores the
initial scope chain and preserves locals. Flex films exercise exception
propagation, return from `finally`, and loop exits. Malformed branch and
handler entries are rejected before the active movie is replaced.
[Playback and verifier test](../tests/avm2_exceptions.cpp)

**In v0.2097**, static variables, constants, methods and accessors link across
ABC blocks. The tests exercise class-side numeric slots, public computed keys,
protected lexical access across packages and rejection of malformed traits.
A class can construct its own instance from the static initializer.
[Static members](AVM2_INHERITANCE.md#static-members)

**In v0.2099**, dynamic AS3 instances read, write and delete their own public
properties by static or computed name. Fixed slots and accessors take
precedence. The `in` operator checks presence without calling a getter.
Access to a missing public property on a sealed instance raises
`ReferenceError`. Changing an Error's public name leaves its type intact.
`EOFError` matches `IOError` and `Error` handlers.
[ABC profile](SWF_DOCUMENT_METADATA.md#abc-container) ·
[Playback test](../tests/avm2_dynamic.cpp)

**In v0.2103**, `hasnext`, `hasnext2`, `nextname` and `nextvalue` run
through the same handlers in the interpreter and JIT. Each loop holds its own
rooted key snapshot. AVM2 walks prototypes, skips deleted own keys, and leaves
authored fixed slots out of the scan. Live StyxRPC views enumerate a sampled
set of keys and read values through the lease. `Array` construction supports
sparse lengths and element lists. Invalid numeric lengths throw
`RangeError #1005`. Flex calls to common Array methods in the AS3 namespace
use the native Array implementation.
[Playback and verifier test](../tests/avm2_enumeration.cpp) ·
[Paired live enumeration](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

**In v0.2104**, AVM2 methods and constructors can collect surplus arguments
in a fresh `...rest` Array. The verifier checks the extra register and arity
at fixed call sites. `Function.call` and `Function.apply` use the same verified
call frame for closures and bound methods. Closures accept an explicit
receiver and bound methods retain their original receiver. Sparse Array
entries supplied to `apply` become `undefined`. `Function.length` reports
the number of formal parameters.
[Fixtures](../tests/fixtures/avm2/README.md#build-variadic-call-tests) ·
[Paired live references through apply](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

**In v0.2105**, ABC methods with `NEED_ARGUMENTS` receive a fresh Array
of the supplied arguments and a non-enumerable `arguments.callee`. The array
contains coerced formal values and surplus arguments and excludes omitted
defaults. Bound methods retain their original receiver and closures retain
their lexical scopes when called through `callee`. Flex closures from
class methods and package functions preserve captured activation slots.
`typeof`, late tests with the `Function` and scalar class tokens, calls and
construction for `Boolean`, `Number`, `int`, `uint` and `String`, and the
public constants `undefined`, `NaN` and `Infinity` share the verified
interpreter and JIT paths.
[Source fixtures](../tests/fixtures/avm2/README.md#build-arguments-and-type-tests) ·
[Paired live references through arguments](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

**In v0.2106**, AVM2 calls public `valueOf` and `toString` on authored
instances and ordinary data objects. Arithmetic and ordering request
a numeric primitive first. String conversion and `trace` request a
string first. A thrown exception propagates from the selected method.
`Object` can be called or constructed. ABC `convert_o` raises the
corresponding TypeError for null and undefined.
[Source and bytecode tests](../tests/fixtures/avm2/README.md#build-object-conversion-tests)

**In v0.2109**, SWF 9 movies use String indexing, ranges, substring search,
splitting, concatenation and case conversion over counted UTF-16. Public and
AS3-namespaced methods are callable directly or through a Function value.
The global Math class supplies its static functions and constants, including
variadic minima and maxima. The numeric classes expose their range constants.
[Source and bytecode tests](../tests/fixtures/avm2/README.md#build-text-and-math-tests)

**In v0.2110**, Array supports `indexOf`, `lastIndexOf`, `forEach`,
`map`, `filter`, `every` and `some`. Search uses strict equality. Traversal
keeps the initial length and reads the current value at each index, including
`undefined` for holes. An extracted AS3 method keeps its receiver. A function
read by a public key can be called with a different Array or a data object
with indexed properties and `length`. Access and callbacks share the active
execution budget in both modes.
[Array handlers](../src/avm2/array_members.cpp) ·
[Source and bytecode tests](../tests/fixtures/avm2/README.md#build-array-method-tests)

**In v0.2111**, `Array.sort` and `Array.sortOn` support AS3 comparators,
public fields and getters, and all five Array sort flags. A stable merge
orders original indices under the shared execution budget. Comparison
errors propagate before writeback. Indexed results retain the source order
in the receiver, and duplicate keys under `UNIQUESORT` return zero.
[Sort implementation](../src/avm2/array_sort.cpp) ·
[Comparisons](../src/avm2/array_sort_keys.cpp) ·
[Array tests](../tests/fixtures/avm2/README.md#build-array-method-tests)

**In v0.2112**, SWF 9 movies can construct, clone and type-check `RegExp`.
`exec` and `test` implement the global cursor. Match arrays retain named
and numbered captures, the input string, and the UTF-16 offset. `String`
uses the same matcher in `match`, `search`, `replace` and `split`.
`replace` accepts replacement tokens or an AS3 function.
The bundled PCRE2-16 build charges matching work to the VM budget.
[PCRE2 source](../external/pcre2/README.md) ·
[RegExp tests](../tests/fixtures/avm2/README.md#build-regexp-tests)

0.2885: [Native lease callbacks for String.replace](AIR_RUNTIME.md#native-module-replace).

**In v0.2113**, [`ByteArray`](../src/avm2/byte_array.hpp) provides SWF 9 binary
I/O. It supports numeric fields in both byte orders, indexed access, the
cursor, overlapping range copies, UTF and zlib. `ByteArray` methods can be
called through `IDataInput` and `IDataOutput`. Reads and decompression can
raise `EOFError` and `IOError`. Additional text encodings and subclasses of
`ByteArray` are pending.
[ByteArray tests](../tests/fixtures/avm2/README.md#build-bytearray-tests)

**In v0.2760**, [versioned ByteArray compression](AVM2_BYTE_ARRAY_COMPRESSION.md)
adds FP10.0 raw DEFLATE and FP11.4 LZMA-alone without changing FP9 zlib calls.
[Bounded standard Worker and MessageChannel](AVM2_STANDARD_WORKERS.md) are implemented; shared byte storage, concurrency and historical reference acceptance remain open.

**In v0.2114**, [`readObject` and `writeObject`](../src/avm2/byte_array_amf.cpp)
round-trip plain data objects and arrays, including cycles and shared
references. `ObjectEncoding` selects AMF3 or AMF0. AMF3 also stores
`ByteArray` contents and uses reference tables for strings and traits.
AMF0 uses the existing AVM1 codec. Class aliases, externalizable types,
XML and AMF3 embedded inside AMF0 are pending.
[AMF tests](../tests/fixtures/avm2/README.md#build-amf-tests)

**In v0.2115**, [`Date`](../src/avm2/date.hpp) accepts the system clock,
timestamps, calendar components and Flash date strings. It exposes `UTC`
and `parse`, local and UTC properties, setters, getters and formatting.
Local time and seasonal offsets come from the platform calendar.
AMF0 and AMF3 read and write `Date`. AMF3 preserves shared date references.
[Date tests](../tests/fixtures/avm2/README.md#build-date-tests)

- Extend verification to track types across control flow and exception handlers. Cover additional callable forms, additional enumeration receivers and Array methods, object conversions for more built-in classes, and the remaining standard exception classes. Track remaining opcodes and Flash Player 9 classes in the compatibility matrix.
- Root future values and captures through the common background GC. Share the work budget and C ABI handlers across nested calls in both execution modes. Verify initialization order and error handling before publishing partial state.
- **Acceptance.** Compare externally compiled samples against the chosen reference for results, effect ordering and diagnostics. Reject malformed indices, types and branches. Exercise collection, an exception from a nested call and budget exhaustion.

## 4. Display and events

**In v0.2116**, SWF 9 constructs `Sprite`, `MovieClip` and `Shape` in the
native scene tree. These objects expose [`Graphics`](../src/avm2/graphics.hpp)
with solid fill and stroke, lines and quadratic curves. The shape methods
append rectangles, rounded rectangles, circles and ellipses to the same
retained paths. `getChildAt`, `getChildIndex` and `removeChildAt` follow the
native display order.
[Display APIs](avm2-display/README.md) · [Pixel checks](../tests/fixtures/avm2/README.md#build-graphics-tests)

**In v0.2117**, [gradient fills](avm2-display/beginGradientFill.md) and
[gradient strokes](avm2-display/lineGradientStyle.md) use the retained
MovieClip paint pipeline. SWF 9 scripts can place a gradient with
[Matrix](avm2-display/Matrix.md) and use linear or radial sampling, an interior
radial focus, three spread modes and encoded or linear-light RGB.

**In v0.2118**, [DisplayObjectContainer](avm2-display/README.md#displayobjectcontainer)
supports indexed insertion, transfer between containers, moves and swaps.
Painting follows the AS3 index order. Timeline move tags and ClipDepth masks
still address the authored slots. The regression exercises both orders on
successive frames and checks a rejected transfer under the execution budget.
**In v0.2119**, [frame control, frame scripts and `ENTER_FRAME`](avm2-display/README.md#timeline)
run on the native timeline. Raw ABC and two SWF 9 builds were checked on all
six architectures.

**In v0.2120**, clips expose named scenes and labels, Stage, `RESIZE` and
propagation of script events. Native bitmap, text, font and morph tags
are admitted. **In v0.2121**, the context root backs the desktop Stage.
Host pointer and keyboard events, script masks and lifecycle events for
script edits, authored placements and Loader content run in both engines.
[Behaviour and sources](AVM2_SCENES_EVENTS.md)

**In v0.2122**, AS3 can edit BitmapData pixels and display the shared source
through Bitmap or a Graphics fill. DisplayObject reuses native bounds,
coordinate transforms and hit testing. Timer and the flash.utils timer
functions deliver through the owner queue.
[Bitmaps, geometry and timers](AVM2_BITMAP_TIMER.md)

[SWF 9 completion stages](SWF9_COMPLETION.md)

- Bind AS3 `DisplayObject`, `Sprite`, `MovieClip`, `Stage` and `Graphics` to the existing scene tree, timelines, geometry and rasterization. Add frame events, input, event phases, listener registration and removal. Expand graphics, text and sound against the SWF 9 matrix.
- **Acceptance.** A document class draws a shape, changes it on `ENTER_FRAME` and responds to a click. Compare pixels and event order. A nested clip advances its own timeline. Unloaded listeners receive no further events.

**In v0.2123** AVM2 exposes native TextField and TextFormat, focus
events and class reflection. [APIs and limits](AVM2_TEXT_REFLECTION.md)

**In v0.2124** the native timeline plays authored PCM and ScreenVideo in SWF 9.
AVM2 also added E4X reads. v0.2125 adds named XML attribute updates,
image loading through VFS and cancellable keyboard focus traversal. [Media tags](AVM2_SWF9_TAGS.md) · [E4X](AVM2_XML.md)

## 5. FlashVM extension parity

**Delivered in v0.2087.** `flashvm.Async.run` starts a function or closure
on the standard native worker. `Task` exposes its status and primitive result
through `poll` and `onDone`. Cancellation and movie replacement stop work that
is waiting on a channel. `Async.post` and `Async.cancel` use the owner scheduler.
[AS3 task reference](ASINC_RUN.md#as3-in-swf-9) · [Worker regression](../tests/avm2_async.cpp)

**Delivered in v0.2088.** An AS3 task can return a graph with shared nodes,
cycles and local queue handles. Direct `Ref` arguments, captures and results
hold live cell leases in a StyxRPC session. AS3 `Channel.open` opens a named
channel on the same session. FlashVM and DisVM exchange references in both
directions and detect a stale cell revision after an AVM2 write.
[Live references](AS_VARIABLE_REFS.md#as3-in-swf-9) · [Named channels](AS3_CHANNEL_OPEN.md) ·
[Worker regression](../tests/avm2_worker_values.cpp) · [Paired regression](../../lib/styxrpc/tests/flashvm/avm2_cells.py)

**Delivered in v0.2089.** AS3 tasks and native queues exchange live references
in a standalone process. A worker can share a native `Mutex` with its owner,
and context cleanup releases an acquired mutex on exit. Local cells hold
detached snapshots of graphs and can outlive the issuing context and queue.
[Local cells](AS_VARIABLE_REFS.md#as3-in-swf-9) · [Lease test](../tests/local_ref_cells.cpp)

**In v0.2095**, `is Ref` and `as Ref` work on native live references.
An interface method in a Flex SWF 9 reads and writes cells from both
FlashVM and DisVM through a named channel. The paired test checks the
cell revision and the returned lease after channel close, over both a
socket pair and TCP.
[Ref contract](AS_VARIABLE_REFS.md#as3-in-swf-9) ·
[Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

**In v0.2096**, a typed `catch (captured:Ref)` keeps the imported live
reference. FlashVM writes through it and returns the same lease to DisVM
after `finally`. A closure can capture the catch slot and pass the same
reference to `Async.run` as a captured and an explicit argument.
[Worker fixture](../tests/avm2_worker_fixture.hpp)

In v0.2097 a static method scheduled through `Async.post` reads its
`Ref` and `Channel` class fields. The paired test returns the original lease
to DisVM over a socket pair and TCP. In v0.2123 `Async.run` takes a static
method with a snapshot of scalar class fields and the retained live Ref.
In v0.2124 the same lease can appear as a package slot, static field and argument.
In v0.2125 multiple live cells and ordinary values share one argument or result
graph, including nested fields and repeated edges.
[Static callback test](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#static-callback-fixture)

**In v0.2106**, assigning a `Ref` to an ordinary AS3 Object property or
Array element keeps the reference value. The paired test passes the
same lease through both and calls `CellDelta.valueOf` to read another
live Limbo record from inside a numeric conversion.
[Ref assignment](AS_VARIABLE_REFS.md#as3-in-swf-9) ·
[Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

**In v0.2109**, AS3 can use the FlashVM String extensions
[`scalarCount`](STRING_SCALAR_COUNT.md) and [`scalarOffset`](STRING_SCALAR_OFFSET.md).
The paired test processes a Unicode string from a Limbo cell, writes the
result through that lease and returns it alongside a numeric cell.
[Paired text fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#text-cell-fixture)

**In v0.2110**, the paired fixture checks that `filter` and `map` retain the
same typed Ref values. AS3 callbacks update two Limbo cells and send both
leases back. The peer checks the changes and lease lifetime over socket
pair and TCP in both engines.
[Paired Array callbacks](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#text-cell-fixture)

**In v0.2111**, an AS3 array comparator reads both Limbo cells through
their live Ref values. The test checks the returned index permutation,
reorders the leases in place and updates both original cells after sorting.
[Paired Array sort](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#text-cell-fixture)

**In v0.2112**, the paired fixture splits the text from a Limbo Ref with
a regular expression and calls an AS3 replacement function. DisVM verifies
the updated text through the original lease.
[Paired text fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#text-cell-fixture)

| Area | Reuse and acceptance |
| --- | --- |
| Tasks and async calls | Lower AS3 `asinc` to ABC using the native worker entry. Verify compiled closures and capture declarations. |
| Live variables | Adapt lexically scoped AVM2 slots and typed instance fields to existing shared cells. Verify deletion and rebinding of those targets. |
| Tables, channels and mutexes | Complete structured transfer with nested live references. Test `NOWAIT`, tokens, cancellation of waits and mutex cleanup on task exit in exchanges among AVM1, AVM2 and Limbo/Dis. |
| StyxRPC, VFS and remote launch | Reuse existing mounts, exports, permissions and codecs for calls from AVM2 to Dis services. Extend the tested Dis-to-AVM2 launch to remote tasks, denial, cancellation and disconnect. Verify protocol changes with DisVM and the standalone libstyxrpc SDK. |

[`asinc` tasks](ASINC_TASK.md) · [Task VFS](ASINC_VFS.md) · [Live references](AS_VARIABLE_REFS.md) · [StyxRPC SDK](../../lib/styxrpc/README.md)

## 6. Compiler, linker and Dis IDE

**In v0.2235** Build and Debug support `Transform` and display list
methods on Sprite and MovieClip subclasses. The linker resolves `this`
and `super` references through authored ancestors.
[Checks](SWF9_COMPLETION.md#v02235)

**In v0.2234** the compiler validates exact event accessor types. The VM
resolves the inherited getter or setter for both literal and computed
property names. [Checks](SWF9_COMPLETION.md#v02234)

**In v0.2231**, the project compiler resolves `Event`, `ProgressEvent` and
`EventDispatcher` bases, checks constructor arity and override signatures,
and emits lexical calls and property access through `super`. The native
Build and Debug worker exports both films with their source information.
[Event project](../tests/fixtures/avm2/project/inheritance/EventDocument.as3) ·
[Build and playback check](../../disVM/runtime/test_as3_inheritance.py)

**In v0.2123** Coco/R records a declaration tree with source spans.
SWL packages compiled ABC blocks as FWS/CWS 9 with a document class.
[Declaration tree](../../compiler/as3/frontend/as3_collect_declarations.md) · [Packaging](../../linker/swl_link_abc_movie.md)

**In v0.2124** the scalar Coco/R frontend and verified FIR produce executable
ABC. Dis IDE Run selects this profile for AS3 files. Full AS3 semantic analysis
still belongs to the separate frontend milestone. [Scalar ABC](../../fir/v1/doc/fir1_abc.md) · [Compiler service](../../ide/COMPILER-SERVICE.md)

- Generate the AS3 scanner and parser with Coco/R from the existing [.atg grammar](../../compiler/as3/frontend/grammar/). Build the checked program representation and ABC emitter on that frontend. The linker packages SWF 9 with `DoABC`, `SymbolClass` and resource linkage.
- Connect IDE Compile, Test and Debug to buffers and VFS. Feed ABC source locations to the existing source tabs, breakpoints, stepping, stack, Watch and console. Apply rebuilds and restarts the application while retaining breakpoints, open sources and watches.
- **Acceptance.** An unsaved AS3 project builds in memory and runs in the IDE. Debug stops in the constructor and a task, lists locals for the selected frame, and stops in changed source after Apply. Check extension syntax and the same workflow with an attached player.

[AS3 compiler](../../compiler/as3/README.md) · [SWL linker](../../linker/README.md) · [Debugger interface](../../ide/DEBUGGER.md)

v0.2126 adds scalar conditions, while loops and transfers to the Coco/R
profile. Dis IDE Debug uses embedded ABC locations and the existing native
guest mailbox for source stops. [ABC debugger](AVM2_SOURCE_DEBUG.md)

## 7. SWF 9 acceptance and performance

### Numeric loops in the register JIT

[Register JIT roadmap](REGISTER_JIT_ROADMAP.md) covers the remaining x64 work,
porting order and method compilation.

On Linux x86-64, FlashVM's default JIT compiles verified stack-neutral
numeric loops to native code. The compiler substitutes explicit virtual
registers for the ABC operand stack. The Int32 path keeps up to four local
values in integer registers. The mixed path keeps up to eight Number locals
in XMM registers and up to three checked Int32 locals in integer registers.
Word operations wrap at 32 bits and stay in the word lane until a Number
consumer needs conversion. The mixed path handles
signed zero, unordered comparisons and conversion from the full binary64
range to Int32 and UInt32. Live values beyond the physical register bank
spill to a growing buffer. Each iteration charges the original instruction
budget and publishes the updated locals before the normal VM runs any
partial iteration.

The original AVM2 JIT remains selectable with `--legacy-jit` or
[`FVM_EXECUTION_LEGACY_JIT`](../include/flashvm/execution_mode.h#L16). `--jit` selects the default JIT, and `--no-jit`
selects the interpreter. Builds can use
`-DFVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS=OFF` to omit the register compiler.
Other platforms, operations outside the supported numeric subset, workers,
debugging and pending collector work use the original path.

[Lowering](../src/avm2/register_jit/register_loop_compile.cpp) ·
[Integer emission](../src/avm2/register_jit/register_loop_x64.cpp) ·
[Mixed emission](../src/avm2/register_jit/register_number_x64.cpp) ·
[Frame and budget](../src/avm2/register_jit/register_loop_runtime.cpp) ·
[Integer tests](../tests/avm2_register_loop.cpp) ·
[Mixed tests and benchmark](../tests/avm2_register_number.cpp)

With tests enabled, run `flashvm_tests_avm2_register_number --benchmark`
from the build directory. It reports median elapsed milliseconds per warmed
invocation for the interpreter, legacy JIT and default JIT. Each test loop
runs 30,001 iterations with matching results and guest instruction counts
across the three modes. The first call compiles and warms the method.

#### Native word shifts

The AMD64 register JIT emits shifts and complement directly in both loops
and straight-line regions. The low five bits of the converted shift count
select the distance. Left and arithmetic right shifts return signed Int32.
Logical right shift widens the zero-extended result to Number, including
values above INT32_MAX. Mixed regions keep the existing Number-to-word
conversion for fractions, NaN and out-of-range operands.

[Three-mode fixture](../tests/avm2_register_flow.cpp) ·
[Shift encoding](../src/avm2/register_jit/register_conversion_x64.cpp)

The `--benchmark-shifts` fixture compares the same work in all three modes.
On Linux x86-64, nine interleaved batches per build each timed 23 passages
after one warm-up, on one logical CPU. These are medians of batch medians in
milliseconds, from baseline `8601ef223` to the new emitter.

| Loop | Interpreter | Legacy JIT | Register JIT |
| --- | ---: | ---: | ---: |
| Complement and signed shifts | 8.443 → 9.200 | 8.403 → 9.268 | 8.689 → 0.053 |
| Logical right shift with Number conversion | 11.770 → 10.661 | 9.518 → 10.466 | 10.042 → 0.079 |

Each passage charges 300,013 or 360,015 guest instructions respectively,
including the result trace. The fixtures return −2 and 4,294,967,294.


#### Immediate shifts on x64

In v0.2906 the register compiler applies the interpreter's conversion and
low-five-bit mask to literal shift counts during compilation. The emitter
uses AMD64 immediate forms for nonzero counts and omits the shift when the
effective count is zero. Dynamic counts still use CL. A count literal with
no further use emits no load. The [fixture](../tests/avm2_register_flow.cpp)
covers a count of 33, negative and NaN counts, an immediate greater than one,
and a count read from a local.

The same shift benchmark interleaved v0.2905 and v0.2906 in 11 batches per
build. Each batch timed 23 warmed invocations per loop and mode on one
logical CPU, Linux x86-64 Release. Values are medians of batch medians in ms.

| Loop | Interpreter | Legacy stack JIT | Register JIT | Register speedup vs prior register / interpreter / legacy |
| --- | ---: | ---: | ---: | ---: |
| Int32 shifts | 9.940 → 9.716 | 9.416 → 9.279 | 0.062 → 0.053 | 1.17× / 183× / 175× |
| Shifts with Number | 12.579 → 12.105 | 11.796 → 11.466 | 0.100 → 0.053 | 1.89× / 228× / 216× |

#### Direct word operands and wrapping negation on x64

v0.2910 folds a literal right operand of Int32 add, subtract, multiply, and,
or and xor to an AMD64 immediate. A sign-extended byte is used when it
represents the entire 32-bit operand. Other immediates use the 32-bit
encoding. `negate_i` now emits `neg eax` after the normal AVM2 word
conversion, including the wrap at −2,147,483,648. A literal shared by
another instruction retains its definition. [Code generator](../src/avm2/register_jit/register_conversion_x64.cpp) ·
[Flow and work fixture](../tests/avm2_register_flow.cpp)

Both existing benchmarks interleaved v0.2906 and v0.2910 for 13 batches per
build. Each batch timed 23 warmed invocations per loop and mode. Linux
x86-64 Release, one logical CPU. The values in ms are medians of batch medians.

| Loop | Interpreter | Legacy stack JIT | Register JIT | Register ratio vs prior register / interpreter / legacy |
| --- | ---: | ---: | ---: | ---: |
| Int32 shifts | 13.115 → 15.222 | 12.716 → 14.403 | 0.053 → 0.047 | 1.13× / 324× / 306× |
| Shifts with Number | 15.081 → 15.602 | 15.377 → 16.585 | 0.099 → 0.075 | 1.32× / 208× / 221× |
| Int32 branching | 15.542 → 14.665 | 10.321 → 11.909 | 0.076 → 0.057 | 1.33× / 257× / 209× |
| Mixed Number/Int32 branching | 14.093 → 16.613 | 14.385 → 15.630 | 0.184 → 0.152 | 1.21× / 109× / 103× |

#### Physical registers for Int32 on x64

Word arithmetic, bitwise operations and comparisons now use the assigned
machine registers directly. A shift with a variable count still uses `CL`.
The emitter preserves the right operand when it shares the destination of a
subtraction. A spilled value uses its existing slot. Mixed numeric regions
use the same emitter when every operand and the result are proven Int32.
[Word emitter](../src/avm2/register_jit/register_conversion_x64.cpp) ·
[Control flow test](../tests/avm2_register_flow.cpp)

Linux x86-64 Release, pinned to one logical CPU. Each build ran 13 series
of 23 warm calls per scenario and mode, alternating with the retained
v0.2906 binary. Times are medians of series medians in milliseconds.

| Scenario | Interpreter | Legacy stack JIT | Register JIT | Register speedup vs interpreter / legacy |
| --- | ---: | ---: | ---: | ---: |
| Int32 shifts | 15.673 | 14.476 | 0.049 | 320× / 295× |
| Shifts with Number | 18.764 | 18.205 | 0.063 | 298× / 289× |
| Int32 branching | 16.893 | 15.093 | 0.078 | 217× / 194× |
| Mixed Number/Int32 branching | 21.786 | 20.727 | 0.160 | 136× / 130× |

The retained register JIT medians were 0.053, 0.098, 0.129 and 0.170 ms
in the same order. These microbenchmarks measure the loops after compilation.

#### Mixed word and Number operands on x64

The register compiler widens a signed Int32 directly from its assigned
register or spill cell with `cvtsi2sd`. Word predicates in mixed and
integer regions share the AMD64 comparison emitter. The emitter handles
one spilled operand without loading it into a scratch register. Number
predicates handle unordered comparisons explicitly.
Scalar Number arithmetic can read a spilled right operand directly from
its cell. The emitter retains the original operand order and uses the
existing two-XMM path for register operands and word conversions.
[Emitter](../src/avm2/register_jit/register_number_x64.cpp) ·
[Word branch encodings](../src/avm2/register_jit/register_x64.cpp) ·
[Register flow test](../tests/avm2_register_flow.cpp)

The same Linux x86-64 Release harness ran 13 alternating series of 23
warm calls per scenario and mode against v0.2917. Times are medians of
series medians in milliseconds, after compilation.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after | Register speedup vs interpreter / legacy |
| --- | ---: | ---: | ---: | ---: |
| Int32 shifts | 15.096 | 14.729 | 0.045 → 0.047 | 321× / 313× |
| Shifts with Number | 19.069 | 17.816 | 0.063 → 0.065 | 293× / 274× |
| Int32 branching | 17.369 | 15.139 | 0.047 → 0.048 | 362× / 315× |
| Mixed Number/Int32 branching | 22.303 | 19.860 | 0.134 → 0.125 | 178× / 159× |

On Linux x86-64 Release, 13 alternating series of 23 warm calls
compared the new scalar operand against the v0.2920 emitter. The spill
test used the same runtime for both emitters. Wall times are medians
of series medians in milliseconds.

| Scenario | Interpreter | Legacy stack JIT | Register JIT before → after |
| --- | ---: | ---: | ---: |
| Mixed Number/Int32 with branches | 22.163 | 20.353 | 0.124 → 0.119 |
| Number with eleven live values | 37.721 | 36.645 | 0.532 → 0.503 |

The [allocator](../src/avm2/register_jit/register_x64.cpp) keeps a read in
its local's machine register if the local stays unchanged through the
last use. Branching regions reuse only physical homes that no block writes.
Word and Number accesses to nearby transfer cells use a shorter AMD64
displacement. The [integer emitter](../src/avm2/register_jit/register_loop_x64.cpp)
aligns the header of a repeating multi-block loop after setting up its
registers. The [flow test](../tests/avm2_register_flow.cpp) also keeps an old
value across a local write and uses the updated one to exit the loop.

The v0.2927 changes were compared with v0.2924 on Linux x86-64 Release
before merging the independent FRE and 3D updates. Each scenario, build
and mode ran 21 alternating batches of 23 warm calls. The table gives
medians of batch medians after compilation, with matching SWF outputs
and guest work across the three modes.

| Scenario | Interpreter, ms | Legacy stack JIT, ms | Register JIT before → after, ms | Speedup over interpreter / legacy JIT |
| --- | ---: | ---: | ---: | ---: |
| Linear Int32 | 11.148 | 9.962 | 0.064 → 0.040 | 279× / 249× |
| Branching Int32 | 17.373 | 15.982 | 0.070 → 0.072 | 241× / 222× |
| Scalar Number | 10.195 | 9.123 | 0.079 → 0.067 | 152× / 136× |
| Mixed Number/Int32 | 22.868 | 21.413 | 0.123 → 0.127 | 180× / 169× |
| Number under register pressure | 37.015 | 33.614 | 0.502 → 0.481 | 77× / 70× |

The [x64 multi-block emitter](../src/avm2/register_jit/register_flow_x64.cpp)
uses sign-extended 8-bit immediates for small debits, inlined work counts
and budget checks. The expanded encoding remains available for a larger
work count.

Linux x86-64 Release, v0.2928 against v0.2927. Each scenario, build
and mode ran 21 alternating batches of 23 warm calls. The table gives
medians of batch medians after compilation, with matching SWF outputs
and guest work across the three modes.

| Scenario | Interpreter, ms | Legacy stack JIT, ms | Register JIT before → after, ms | Speedup over interpreter / legacy JIT |
| --- | ---: | ---: | ---: | ---: |
| Linear Int32 | 9.660 | 9.622 | 0.023 → 0.041 | 236× / 235× |
| Branching Int32 | 16.165 | 15.260 | 0.046 → 0.077 | 210× / 198× |
| Scalar Number | 10.364 | 9.239 | 0.068 → 0.068 | 152× / 136× |
| Mixed Number/Int32 | 22.717 | 20.819 | 0.129 → 0.133 | 171× / 157× |
| Number under register pressure | 39.071 | 34.388 | 0.466 → 0.454 | 86× / 76× |

#### Instance fields and virtual calls

The Linux AMD64 register compiler supports numeric fields of authored classes
by positional slot and public name, and positional slots on Sprite and
MovieClip. It binds live fields on entry, keeps unaliased fields in the
scalar register allocation and publishes their final values on exit.
When different locals can reach the same field, both operations address
the live slot directly. Each write applies the declared Number, int or uint
conversion. A field that still needs to be created uses ordinary dispatch
on its first write. Straight-line regions can also load and store these
fields outside loops. [Field lowering](../src/avm2/register_jit/register_objects.cpp) ·
[Slot guards](../src/avm2/register_jit/register_members.cpp) ·
[AMD64 field address and transfer](../src/avm2/register_jit/register_x64.cpp)

A same-script virtual method can be inlined when it performs straight-line
numeric work on its arguments and fields. This includes methods returning
a value and calls made for their effects. Entry rechecks the declaring
token, scope and frame budget. For a subclass it also verifies the resolved
field or method. Overrides with a different target and calls under
tracing or sampling go through ordinary dispatch. The guest work includes
the original instructions of the caller and callee. Public name lookup
remembers a successful read and write declaration for the last class at
each linked public name, while field access still reads the current
receiver's storage. [Name lookup](../src/avm2/class_layout.cpp) ·
[One-shot regions](../src/avm2/register_jit/register_regions.cpp)

Run `flashvm_tests_avm2_register_objects --benchmark-members` to repeat
the comparison below. Each row measures 4,097 iterations per invocation
on one Linux x86-64 CPU. The results are median milliseconds from eight
invocations after one warmup on 29 December 2026, from v0.2865 to v0.2867.
All modes agree on the output and instruction charges. Each row enters
the register loop once per invocation in v0.2867.

| Scenario | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| Inherited method | 15.2122 → 13.9223 | 15.0171 → 14.0311 | 16.2942 → 0.0450 |
| Two receivers sharing a field | 20.7605 → 17.0709 | 19.2270 → 21.4130 | 23.3264 → 0.0636 |
| Method with a field result | 16.2907 → 14.6208 | 15.2046 → 15.1977 | 15.9313 → 0.0500 |
| Void method updating a field | 15.1880 → 16.8414 | 15.6663 → 16.1465 | 15.7070 → 0.0453 |
| Sprite slots | 2.0494 → 1.9639 | 1.7668 → 1.8417 | 1.7277 → 0.0431 |

The same fixture verifies each instruction budget boundary on fixtures
with aliased slots, inlined stores, display slots and forward regions.
Its `--benchmark` mode also runs the prior 30,001-iteration positional,
named and conditional cases. [SWF fixture and benchmark](../tests/avm2_register_objects.cpp)

<a id="borrowed-call-values"></a>
#### Strings and object references in inlined calls

The Linux AMD64 compiler can pass and return a rooted String or authored
object through nested inlining. A callee's local copies refer to the original
activation slot. The entry guard checks source-preserving coercions and the
resolved target of each call. The original slot stays live for the region.
Numeric results go to machine registers. A String can supply its UTF-16
length or an ASCII character code, and an object can supply its numeric
fields. A numeric branch in the caller can include a nested call. Recursive
targets, changed receivers, non-ASCII character access and operations that
need ordinary coercion use the general handlers. The deepest chain is checked
against the existing frame and memory budgets. Work includes every original
callee instruction and the byte charges for character access.

[Argument and result lowering](../src/avm2/register_jit/register_objects.cpp) ·
[Coercion guards](../src/avm2/register_jit/register_members.cpp) ·
[Frame accounting](../src/avm2/register_jit/register_loop_runtime.cpp)

Run `flashvm_tests_avm2_register_borrows --benchmark` for the medians below.
Each sample times eight calls of 1,024 iterations after one warmup, with
seven samples pinned to one Linux x86-64 CPU on 29 December 2026.
The conditional case calls the methods on odd iterations.
Milliseconds, v0.2868 baseline and v0.2869.

| Operation | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| String length | 6.6488 → 6.8242 | 6.3496 → 6.6071 | 6.4191 → 0.0267 |
| ASCII character code | 6.7621 → 6.9418 | 6.0821 → 6.7773 | 6.1481 → 0.0281 |
| Object field | 14.1471 → 13.6356 | 13.3662 → 14.2110 | 13.6667 → 0.0355 |
| Object field in a conditional branch | 7.7742 → 7.6332 | 7.8124 → 7.5216 | 7.3993 → 0.0205 |

The fixture also compares every work cutoff and checks UTF-16 lengths,
null errors and numeric coercion of a string used as a character index.
[SWF fixture](../tests/avm2_register_borrows.cpp)

<a id="branches-in-inlined-methods"></a>
#### Branches inside inlined methods

Acyclic inlined methods can take forward branches, make nested calls and
return early to a shared continuation. The compiler joins numeric locals
through private scratch homes. A borrowed value can cross a join when both
paths preserve the same source. Each return checks its declared conversion.
Field writes execute only on the chosen path. The compiler uses the
longest path to reserve enough work for an iteration and debits each
original block on entry, including the actual instructions of nested calls.
An iteration that cannot fit resumes through the regular handlers. Regular
dispatch also covers unproved callee back edges, incompatible joins
and guards that fail at entry. [Callee control flow](../src/avm2/register_jit/register_inline_flow.cpp) ·
[AMD64 edges and work](../src/avm2/register_jit/register_inline_x64.cpp)

Run `flashvm_tests_avm2_register_borrows --benchmark-branches` to repeat
the comparison. Each sample times eight calls of 1,024 iterations after
one warmup. The median of seven samples is shown in milliseconds on
Linux x86-64 pinned to one CPU on 29 December 2026, v0.2869 → v0.2871.
Output and guest work match across modes. The fixture checks each work
boundary, conditional stores and the path where a local stays undefined.
[SWF fixture](../tests/avm2_register_borrows.cpp)

| Scenario | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| Early returns | 9.6816 → 9.4972 | 9.3383 → 9.3198 | 13.5342 → 0.0245 |
| Joined local | 10.4224 → 9.3978 | 9.2237 → 9.3197 | 9.2644 → 0.0326 |
| Nested branches | 10.0148 → 9.5290 | 9.4075 → 9.7962 | 9.4962 → 0.0537 |
| Branch in caller and callee | 9.9878 → 8.2094 | 7.6778 → 8.1818 | 8.2702 → 0.0208 |

#### Counted cycles inside inlined methods

The Linux x86-64 register JIT emits direct back edges for signed-integer
countdowns to zero and ascending counts with literal bounds. It accepts both
bottom-tested and top-tested cycles when the first body entry is established,
the update cannot be bypassed and the counter cannot wrap. Early exits and
guarded writes to fields stay on their original paths. Values defined before
the cycle stay live across its back edge. The native entry reserves enough
work for the full iteration, then charges each block actually executed.
Cycles with unproved bounds or incompatible local values use regular dispatch.
[Cycle proof](../src/avm2/register_jit/register_inline_counted.cpp) ·
[Control flow](../src/avm2/register_jit/register_inline_flow.cpp)

`flashvm_tests_avm2_register_borrows --benchmark-callees` reports the median
of seven samples on one Linux x86-64 CPU. Each sample times eight calls of
1,024 outer iterations with eight inner iterations per call after one warmup.
Times are milliseconds, v0.2872 → v0.2873. Checks cover every work cutoff,
field writes before an early exit and fallback when a second write to the
counter invalidates the proof. [SWF fixture](../tests/avm2_register_borrows.cpp)

| Scenario | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| Countdown to zero | 69.6754 → 67.9509 | 67.8312 → 68.6701 | 6.5668 → 0.1883 |
| Ascending count | 71.8300 → 74.4017 | 67.5572 → 70.0740 | 6.3085 → 0.1899 |
| Top-tested cycle | 68.6133 → 68.4221 | 67.5367 → 70.5663 | 6.6176 → 0.1929 |

#### Argument-dependent callee bounds

Signed ascending cycles and countdowns may take endpoints from the caller's
unchanged numeric locals. The compiler traces those arguments through the
inlined calls and checks that every path preserves them. At entry, it checks
that each endpoint is exactly representable and evaluates the nested work
reservation before the machine code changes guest state. Multiplication and
addition use checked host-width arithmetic. If the total cannot be reserved,
the existing dispatch resumes from the original entry. The leaf debits the
blocks that actually ran. Proven counters use the signed-word register lane.

`flashvm_tests_avm2_register_callee_bounds` compares the result and work at
every instruction-budget cutoff, including nested dynamic counts, zero trips,
fractional inputs, a reassigned source and early exit from the full signed
range. `--benchmark` reports the median of five warm samples on one Linux
x86-64 CPU. Each sample visits the innermost body 1,048,576 times.
[Work reservation](../src/avm2/register_jit/register_budget.cpp) ·
[Tests](../tests/avm2_register_callee_bounds.cpp)

| Mode | v0.2873, ms | v0.2876, ms |
| --- | ---: | ---: |
| Interpreter | 1093.9168 | 1110.9636 |
| Legacy JIT | 1069.0215 | 1211.8916 |
| Register JIT | 4.3554 | 2.8177 |

#### Pause, step and cancellation in native loops

A long register loop with an attached mailbox, debugger or worker returns
to the VM owner after each bounded slice. It first writes back locals and
fields and charges the operations already executed. A Pause request stops
on the next original bytecode instruction. Step resumes at that instruction.
An armed offset or source breakpoint uses normal bytecode dispatch for its
affected region. While debugging, calls keep their own activation and
backtrace. An inlined cycle that would exceed the polling quantum in a
single iteration runs its actual callee, where the inner loop can yield.

Five warm runs on one Linux x86-64 CPU, 1,048,576 innermost visits per run.
All runs returned the same count and charged 18,931,910 operations
including warmup. Times are medians in milliseconds.

| Mode | Mailbox before | Mailbox after | No mailbox before | No mailbox after |
| --- | ---: | ---: | ---: | ---: |
| Interpreter | 1026.8742 | 1084.0641 | 1036.5404 | 1110.7054 |
| Legacy JIT | 1020.8422 | 1066.0716 | 1057.4796 | 1124.8589 |
| Register JIT | 1030.2216 | 5.7401 | 2.7352 | 2.7127 |

[Runtime checkpoints](../src/avm2/register_jit/register_checkpoint.cpp) ·
[Pause and cancellation replay](../tests/avm2_register_checkpoints.cpp) ·
[Benchmark](../tests/avm2_register_callee_bounds.cpp)

#### Source stops outside a register region

The compiler records only the range of actual ABC line marks covered by
each loop or forward region. On entry and after a debugger poll, the owner
checks the current breakpoints by exact file and line. A stop in another
file or at the continuation leaves the loop eligible. A conditional stop
inside it returns control to the instruction handlers before the marked
line. Return conditions stay on the original return instruction.

Run `flashvm_tests_avm2_register_callee_bounds --benchmark-source` with
the debugger attached and a stop on an unexecuted line in the same file.
Five warm Linux x86-64 runs pinned to one CPU returned 1,048,576 visits
and charged 21,041,350 operations including warmup and ABC line markers.

| Mode | Before, ms | After, ms |
| --- | ---: | ---: |
| Interpreter | 1152.9612 | 1217.3922 |
| Legacy JIT | 1176.4898 | 1243.8075 |
| Register JIT | 1192.2831 | 9.7081 |

These are medians for the guest loop. They exclude editor input and
presentation. The [debugger test](../tests/avm2_register_checkpoints.cpp)
also installs a conditional stop between slices, checks a field and
local at the first matching instruction and stops again at the exit.
[Source mark lookup](../src/avm2/debug_frame.cpp)

#### Branches inside register loops

Numeric `if/else`, `break` and `continue` can run inside the same native loop
as scalar arithmetic, fixed field accesses and inlined scalar calls. The
compiler accepts an acyclic body with a common loop header and a common exit.
Basic-block boundaries preserve the operand stack and join through live locals
and fields. Values left untouched by a path retain their incoming values.
The generated AMD64 code counts the guest instructions of each taken block,
including only the calls on that path. Before starting another iteration it
checks the cost of the longest path. At a budget boundary, ordinary dispatch
resumes at the loop header with the current locals and fields. Loops carrying
operand-stack values across block boundaries use ordinary dispatch.

Run `flashvm_tests_avm2_register_flow --benchmark` to compare word and mixed
Number/Int32 branching loops. `flashvm_tests_avm2_register_objects --benchmark`
adds a case with a virtual method called only on one branch. Both compare the
interpreter, legacy JIT and default register JIT on the same guest work.
[Control-flow lowering](../src/avm2/register_jit/register_flow.cpp) ·
[AMD64 branches](../src/avm2/register_jit/register_flow_x64.cpp) ·
[Flow tests and benchmark](../tests/avm2_register_flow.cpp)

#### Forward register regions and typed Math calls

The Linux AMD64 register JIT also lowers straight-line arithmetic inside
ordinary AVM2 methods. A region starts on a verified bytecode boundary
and stops at alternate control entries. Its entry checks
the exact numeric operands, pending exception and fault state, debugger
and worker controls, GC state and remaining guest work. The native leaf
publishes written locals and an optional scalar result before ordinary
dispatch resumes. The bytecode return still handles the declared result
conversion. Worker calls use the ordinary checked path, with control
checks at entry, taken backward edges and return. The debugger attaches
and detaches the existing named frame at method boundaries.

The extension callback [`FVM_NativeFunction`](../include/flashvm/value.h#L41)
consumes a counted array of rooted tagged [`FVM_Value`](../include/flashvm/value.h#L26) arguments and writes
the tagged result through an output pointer. The AS3 `Math` adapter checks
arity, performs guest coercion and calls the shared scalar kernel. A native
region with an exact `Math` receiver and already numeric operands calls the
same `double(double)` or `double(double, double)` kernel through the C ABI.
Arguments and results travel through `xmm0` and `xmm1` at that boundary.
Dynamic receivers, guest coercion, variadic extrema and stateful random
calls use the ordinary path.

Run `flashvm_tests_avm2_register_regions --benchmark` for two warmed
12,000-call batches. On native Linux x86-64 on 29 December 2026, the
median of nine batches took the following times in milliseconds.

| Method | Interpreter | Legacy JIT | Register JIT |
| --- | ---: | ---: | ---: |
| Straight-line arithmetic | 23.192 | 24.202 | 3.397 |
| Arithmetic with a typed `Math.pow` call | 21.913 | 22.031 | 13.742 |

[Region lowering](../src/avm2/register_jit/register_loop_compile.cpp) ·
[Typed kernels and the AS3 adapter](../src/avm2/math_members.cpp) ·
[AMD64 C call](../src/avm2/register_jit/register_number_x64.cpp) ·
[Budget, coercion and exception regression](../tests/avm2_register_regions.cpp)

#### String length and character scans

The context remembers validated UTF-16 lengths alongside complete immutable
string allocations. For an ASCII string, the byte count is also the unit
count. The ordinary `charCodeAt` path uses that result for direct byte
indexing, or uses a borrowed decoded view or a counted scan for Unicode.
Only already numeric indices use this shortcut. Dynamic coercion and
worker cancellation retain their ordinary checks.

The AMD64 register JIT now reads the UTF-16 length of an invariant string
local at region entry. It also lowers adjacent local receiver, numeric
index and public `charCodeAt` instructions to a bounds check and one
byte load for validated ASCII. The string remains rooted in the original
activation. Forward fragments and linear loops charge the exact original
per-call byte work. On a type or budget mismatch, ordinary dispatch
resumes at the original instruction. Unicode character indexing uses the
ordinary path. Branching loops can use individual forward fragments.

The [string regression](../tests/avm2_register_strings.cpp) checks
embedded NUL, Cyrillic, a supplementary pair, numeric index edges and each
guest budget boundary. `flashvm_tests_avm2_register_strings --benchmark`
measures eight warmed scans of 4,096 ASCII bytes. On native x86-64 on
29 December 2026, the median of seven runs was 100.331 ms in the interpreter,
99.220 ms in the legacy JIT and 0.114 ms in the register JIT. Each mode
reported 151,400,551 guest work units for the warmup and timed scans,
including the byte charges made by the original String contract.

[String allocation metadata](../src/core/string_pool.cpp) ·
[Ordinary character reads](../src/avm2/string_members.cpp) ·
[String admission and accounting](../src/avm2/register_jit/register_loop_runtime.cpp) ·
[AMD64 bounds and byte load](../src/avm2/register_jit/register_number_x64.cpp)

<a id="dictionary-probes"></a>
#### Dictionary reads in register loops

The [Linux AMD64 lowering](../src/avm2/register_jit/register_dictionary.cpp)
recognizes a local receiver followed by a local or literal key and a public
computed read. With an invariant Dictionary and key, a numeric result is
loaded once at entry. The activation keeps both inputs live. Each new entry
checks the receiver and repeats the lookup. With a changing numeric local,
the [typed call](../src/avm2/register_jit/register_dictionary_x64.cpp)
passes the key in xmm0. Only linear loops with all such probes before the
first write can use this form. A miss or a nonnumeric result resumes ordinary
execution at the start of the unfinished iteration. Completed iterations
retain their results and guest charges. Debug stops and workers keep their
usual instruction handlers.

Run the [SWF fixture](../tests/avm2_register_dictionary.cpp) with
`--require-register-dictionary` to check native entries, type changes,
misses and every work boundary. Its `--benchmark` mode times eight calls
of 1,024 reads each after one warmup. The string key was inserted after
the numeric keys. The changing key visits each number from 0 to 1,023.
Each playback charged 100,475 units including setup and warmup. Median
milliseconds from seven runs pinned to one Linux x86-64 CPU on 29 December
2026, comparing v0.2862 with this change, are shown below.

| Key | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| Fixed String | 44.9276 → 1.1167 | 39.6810 → 0.9966 | 35.4996 → 0.0245 |
| Changing Number | 23.5655 → 1.1903 | 19.2654 → 1.2340 | 19.5069 → 0.1423 |

The separate [native fixture](../tests/avm2_dictionary_index.cpp) with
`--benchmark` measured 8,192 boxed numeric probes against 1,024 keys.
Hits went from 19.7149 to 0.1694 ms and misses from 38.7373 to 0.0859 ms.
These microbenchmarks isolate [Dictionary](AVM2_SWF10_CONTAINERS.md#dictionary)
access and the surrounding loop. They do not measure IDE response time.

<a id="sequence-indexing"></a>
#### Numeric Array and Vector indexing

In v0.2864 the interpreter and both JITs [share numeric access](../src/avm2/numeric_index.cpp)
to existing plain Number elements. An integral index no longer needs a temporary
property name. Array uses its own indexed table. Vector uses contiguous storage
and applies the usual signed or unsigned conversion on integer writes. A hole,
a length change, a reference or a nonstandard descriptor returns to
[ordinary dispatch](../src/avm2/dynamic_access.inc) before changing any value.

The Linux AMD64 register JIT [checks the receiver on entry](../src/avm2/register_jit/register_loop_runtime.cpp).
For a `Vector.<Number>` parameter, [generated loads and stores](../src/avm2/register_jit/register_vector_x64.cpp)
check the index, tag and metadata directly and keep live values in registers.
Other numeric sequences use a [typed call](../src/avm2/register_jit/register_dictionary_x64.cpp)
with the index in xmm0 and the value to store in xmm1. The activation roots
the container until the loop exits. A linear loop can read several elements
before its first write. A store can start with a local receiver at the loop
head. No further fallible probe may follow it. Even a constant index is read
again on each iteration when a second local can alias the destination.
A failed guard resumes at the first uncharged iteration.

Run the [SWF test](../tests/avm2_register_containers.cpp) with
`--require-register-containers` to check native entries, aliases, exceptions,
traces and instruction budgets. The [slot tests](../tests/avm2_numeric_index.cpp)
also cover watch and read-only flags, holes and non-finite indices.
With `--benchmark`, each sample times eight calls over 1,024 elements after
one warmup. Reads sum all indices. Updates add one to each element through
two aliases and return the last value. Both Vector cases use the same
Number storage. Only the parameter declarations differ.

Median milliseconds over seven runs on one Linux x86-64 CPU on 29 December
2026, v0.2863 → v0.2864. Work including setup and warmup stayed at 100,468
for Array reads and 118,936 for updates. Both Vector variants used 100,485
and 118,953 respectively. These timings cover the guest loops only.

| Operation | Interpreter | Legacy JIT | Register JIT |
|---|---:|---:|---:|
| Array, read | 15.2870 → 1.3213 | 15.6221 → 1.1806 | 14.6392 → 0.0574 |
| Array, update | 24.0252 → 1.8223 | 23.4118 → 1.6520 | 23.5762 → 0.0553 |
| Vector, wildcard parameter, read | 4.1361 → 1.1990 | 3.7017 → 1.0465 | 4.1507 → 0.0585 |
| Vector, wildcard parameter, update | 6.5664 → 1.4975 | 6.7518 → 1.3128 | 6.1885 → 0.0450 |
| Vector, typed parameter, read | 4.2739 → 1.1584 | 3.7931 → 1.0209 | 4.4231 → 0.0240 |
| Vector, typed parameter, update | 6.7637 → 1.5112 | 6.4412 → 1.3500 | 8.2277 → 0.0182 |

- Maintain a Flash Player 9 matrix of tags, opcodes and APIs with versions, tests and known discrepancies. Keep source and reproducible builds for external samples. Test real movies, playback and debugging, mixed movies and existing AVM1 regressions. Record results with and without StyxRPC and for each tested platform and graphics configuration.
- Maintain native parity on x86, x86-64, ARMv7, ARM64, RV32 and RV64 as ABC coverage grows. Exercise branches, calls, exceptions, GC and debugger stops in both modes. Profile hot paths before optimizing.
- **Release criterion.** Each claimed SWF 9 feature has a reproducible test and documented API boundaries. Claim full compatibility after closing the matrix and running an independent SWF corpus.

Next language work includes additional constructors, callable forms and enumeration receivers. The
extension work continues with live variables and nested reference transfer. Scene events can use the existing
dispatcher.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_EXECUTION_LEGACY_JIT` | enum constant | [include/flashvm/execution_mode.h:16](../include/flashvm/execution_mode.h#L16) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
