[Explicit binary/debug export — Ctrl+F7 / Ctrl+Shift+F7](ARTIFACT-EXPORT.md)

[Revision-bound graphical Build / Панель сборки](BUILD-PANEL.md)

# Compiler jobs on Dis — v0.1905

[Русский](COMPILER-SERVICE.ru.md) · [Workspace](WORKSPACE.md) · [Worker interface](dis/bridge/idecompiler.m) · [Native interface](../disVM/module/fircompiler.m) · [C99 service](../disVM/compiler/compiler_engine.h) · [Tutorial](dis/examples/compiler-service/README.md)

The [build panel](BUILD-PANEL.md) sends the exact editor snapshot and source path
to the native module. The Limbo worker submits the result with the original
workspace ticket and revision. A named Limbo build runs the same packaged
Coco/R, FIR and NC64 linker as the standard runtime build. It returns Dis and an
`.sbl` map for its linked instructions.

The full compiler runs inside DisVM for each named build. It reads
the main source from the editor snapshot and requests each include through the
caller's DisVM namespace. [compileworkspace](../disVM/runtime/FIRCOMPILER-COMPILEWORKSPACE.md)
can supply immutable editor buffers for those logical paths. Lookup uses
the editor copy first and then the file beside the logical source path.
`/include/limbo` supplies the standard interfaces, with headers embedded in
DisVM as a fallback for absent names. Compiler intermediates, diagnostics, Dis
and symbols use private buffers in memory.

## Three interfaces and ownership

| Layer | Interface | Responsibility |
| --- | --- | --- |
| Host library | dvm_compile / dvm_compile_dispose | Source → verified FIR → optional optimization → complete artifact |
| Native Dis module | $Fircompiler.compile | Capture the source and options, compile the chosen target and copy the results into Dis |
| Limbo worker | idecompiler.start → request channel | BeginBuild snapshot, native call, FinishBuild admission, unique reply and shutdown |

The C99 library is independent of VM headers. Inputs are borrowed immutable UTF-8
bytes. Every stream, FIR module and linker context is private; success owns exact
artifact/debug byte buffers, and failure exposes neither partial output. Dispose
both buffers exactly once (repeated disposal is safe). Reusing an output object
requires disposal before another compile. Calls are serialized because the source
parser has process-global state. No source parser has been added outside Coco/R.

The native boundary captures the generated frame before callbacks. Packed result
slots use byte copies. Previous mapped roots are validated together and cleared
before destruction. Each new array is rooted before the next allocation; protected
publication releases all C buffers even if Dis allocation raises. The input byte
snapshot and namespace selection belong to the native call. The resident leaves
managed heap admission while compiling. Byte arrays may use canonical or
pointer-free one-byte module-local descriptors; descriptor identity alone does
not establish their primitive layout in NC64.

The worker retains loaded modules and the borrowed workspace endpoint on its
server stack. It owns no document and never shuts down the workspace. Shutdown
is FIFO and terminal: consume its acknowledgement and do not send again. Requests
without a reply endpoint are ignored; valid endpoints receive exactly one reply.
A missing native module makes start return nil.

## Formats, budgets and diagnostics

Call `compile(language, target, optimize, source, path)` with language 1..4
(AS1, AS2, AS3, Limbo), a supported target and optimize 0 or 1. `source`
is UTF-8 bytes. For Limbo/Dis give `path` as a relative or absolute logical source
name in the caller's namespace. The name may identify an unsaved file. An empty
path selects the bounded in-memory source profile for Limbo/Dis. Other targets
use that profile regardless of path. Targets 1–4 select Dis, FIR, SWF 8 with
AVM1, or Actions. Target 7 (`Fircompiler->Swf9`) compiles a standalone AS3
script or document class to CWS 9. Its debug array is nil. Dis IDE uses the
project entry for imported source files and embedded ABC locations for Debug.
[ABC backend](../fir/v1/doc/fir_abc_module.md)

Named AS1/AS2 workspace builds call `Fircompiler.compilelegacy` rather than
the single-buffer entry point. Relative `#include "file.as"` directives on
separate lines use the captured Dis namespace and the editor's unsaved file
snapshots. Nested includes are expanded before parsing; the total expanded
input is limited to 64 KiB, the active chain to 32 files and the number of
include occurrences to 128. Missing, malformed and cyclic includes fail with
the original logical path and line. Debugging uses the expanded frozen source;
individual include-file breakpoints are not yet mapped.
[Example projects](examples/help-workflow/README.md)

FIR output is canonical. Dis uses the existing NC64 scalar/hosted backend. SWF is
a complete SWF8 file produced from a private SWO through libswl_core with stage
640×480, 12 fps and extensions disabled. Target-incompatible operations fail
explicitly; no partial SWO is mislabeled SWF. The same CLI options reproduce the
service's bytes. Native compilation does not execute or publish these artifacts.

`Fircompiler->Actions` accepts only AS2 in the
[AS2 View](../compiler/as2/view/README.md) source profile. It returns one
verified standard AVM1 block for a SWF `DoAction` tag, including ActionEnd.
The debug array is nil. Source and action limits are `MaxFrameSource`
(8,192 bytes) and `MaxFrameActions` (32,767 bytes). The caller receives a
source diagnostic with a one-based line when available. Scene Test, Debug and
export send this target the frame source from the current snapshot. The Limbo
service returns AVM1 bytes over the executable VFS node. On hosts with
`fmemopen`, the in-process compiler keeps its seekable FIR, SWO and output
streams in heap memory, including temporary streams opened by the FIR parser.
That path and named Limbo compilation both run with an unavailable `TMPDIR`.

Test builds the timeline and vector tags in a FlashVM worker from the snapshot
and compiled actions. It hands the finished SWF bytes to the preview FlashVM in
memory. Only an explicit export opens a destination SWF file.

Named Limbo sources and includes, and AS3 sources compiled to ABC, can each
hold up to 2 MiB. The numeric source profile accepts 64 KiB. Artifacts and
debug results each have a separate 2 MiB budget. The workspace keeps its
aggregate 8 MiB budget. An explicit export request chooses its output path.

| Stage | Meaning |
| --- | --- |
| Ok (0) | Complete artifact and its debug bytes |
| Invalid (1) | Invalid option/input representation |
| Source (2) | Source-library rejection; inspect diagnostic kind and location |
| Verify (3) | FIR reader/verifier/optimizer rejection |
| Backend (4) | Dis, object or linker rejection |
| Resource (5) | Native allocation/staging/output failure |
| Limit (6) | Source or output service budget exceeded |

The native tuple returns the build log and the first located error's kind, line
(one-based), UTF-8 byte offset (zero-based), byte length, logical include path
and message. An empty path refers to the source passed to `compile`. A positive
line and offset -1 identify a whole line. A syntax error from named Limbo
includes the byte position. A semantic error includes the physical line.
An absent location uses line=0, offset=-1, length=0. The named profile preserves
the module name and logical source paths in `.sbl`. The bounded profile returns
original FIRDBG1 source provenance and uses the module name `ide_build`.

The worker Reply.status is a workspace status; Reply.compiler is the native
stage or -1 if no compilation ran. A failed native compile is submitted through
FinishBuild and normally returns BuildFailed. A newer ticket or changed source
can instead produce Conflict. Debug is returned only after admitted success.
Artifact bytes are fetched separately through workspace.Artifact, which copies
again. A failed job preserves the previous successful artifact only while its
source revision is current. A result from an old real snapshot cannot replace a
newer document, even if its compilation succeeded.

The calling Dis resident waits. Named compilations from separate residents can
run in parallel. Resident cancellation interrupts the private source stream and
the current include wait on providers that support cancellation. A build-panel
request itself has no cancellation operation. Workspace checks the revision
again before admitting the result.

## AS3 projects

The native [C99 exact SWF target API](../disVM/compiler/dvm_compile_as3_project_ex.md) is available separately; the existing Limbo compileproject entry retains its previous profile.


Open the entry script or document class and its named `.as3` dependency buffers. Build and Run
compile the entry and the transitive imports from those snapshots. A library
contains one public package function with `Number` parameters and a `Number`
result. Code can use the existing scalar `if`, loops and expressions. Imports
name functions explicitly, such as `import shop.quote;`. Calls are checked
against the declared arity before SWL links the movie. Unrelated buffers are
ignored. Missing imports and errors in used modules identify the affected file.

Declare a public document class whose inheritance chain reaches
`flash.display.MovieClip` or `flash.display.Sprite`. An authored superclass
can be fully qualified, imported explicitly or named in the same package.
Open its source and the other ancestors in the workspace. The document
constructor must accept zero arguments because the player creates the root.
Other constructors accept required `Number` parameters. A leading
`super(...)` forwards numeric expressions to the resolved base constructor.
An omitted constructor or `super()` receives the default base call. The
constructor can read or assign Number display properties such as `this.x`
and draw with `this.graphics.beginFill`, `drawRect` and `endFill`.
On a direct `Sprite`, `MovieClip` or `SimpleButton` base, the compiler accepts
Boolean reads and assignments for `mouseEnabled`, `doubleClickEnabled` and
`tabEnabled`, and numeric reads and assignments for `tabIndex`. The player
converts `tabIndex` to an AS3 `int`. On `Sprite` and `MovieClip` the compiler
also accepts Boolean `mouseChildren` and `tabChildren`.
`MovieClip` also provides frame properties and navigation. Frame and scene
names are string literals. `this.addFrameScript` accepts frame indices
starting at zero, each followed by an imported function or an instance method
without parameters.
Display bases also accept `this.addEventListener` and
`this.removeEventListener` with a string event name and a bound method or
imported function that accepts one argument. Registration can include
Boolean capture and weak-reference arguments and a numeric priority.
An ordinary method may declare a `*` formal to read the event value.
The source profile treats that binding as read-only.
[Native member signatures](../fir/v1/include/fir_abc_display.h) ·
[Build and Debug regression](../flashVM/tests/fixtures/avm2/project/StatefulDocument.as3)

Classes can declare typed public, protected and private fields, constants and
methods. A method or accessor can be declared `final`.
An instance field initializer can use an unqualified instance field name or
call a method by its class name. Build and Debug evaluate computed instance
fields in declaration order before evaluating arguments to the base
constructor. Literal slot defaults are available when the instance is
allocated. Omit a function or method formal or result annotation to use `*`.
Bare return and fallthrough from a wildcard result return `undefined`.
Use `this` for instance access and calls in method bodies. The compiler resolves
references after it reads the class,
so a field or method can appear after its first use. A subclass sees its
inherited public fields and methods. A matching `override` replaces a public
method on the original receiver, including calls made inside a base method.
Each class keeps its own private names. A class without `extends` uses
`Object` and can be created by linked ABC, including a Flex library.
The compiler emits its class without a document binding.

Native Build and Debug accept constructor values from local variables,
property selectors on those values and grouped expressions. They evaluate
the constructor before its arguments. A statically named class still uses
the project linker's constructor signature check.
Array and Object literals evaluate entries from left to right. Array
elisions preserve the length and leave the corresponding indices absent.
Object keys may be identifiers, string literals or numeric literals.
Build and Debug accept single statements as the bodies of `if`, `else`,
`while`, counted `for` and `do`. An unbraced `else` belongs to the nearest
unmatched `if`. A `continue` in a counted loop still executes its step.
Use `for (key in receiver)` for names and `for each (value in receiver)`
for values. The loop can target an existing local or declare a local with
`var` where the source profile admits local declarations. The receiver
is evaluated once. The compiler emits ABC enumeration with a separate
receiver and cursor for each loop.
[Enumeration fixture](../flashVM/tests/fixtures/avm2/project/OptionalBase.as3)
[Build and Debug example](../flashVM/tests/fixtures/avm2/project/DefaultsDocument.as3)

`switch` evaluates its selector once, then tests case expressions in order
with strict equality. The dispatch uses `default` only after a search
without a match. Fallthrough enters the following body directly. A `break`
exits the closest loop or switch, and `continue` uses the closest loop.
Declare locals used by the cases before the switch, as for other control
bodies in this source profile. [FIR source lowering](../fir/v1/compiler/lower_switch.inc) ·
[Build and Debug fixture](../flashVM/tests/fixtures/avm2/project/OptionalBase.as3)

Native projects compile `throw expression;` as a terminal ABC instruction.
The operand is evaluated once and propagated by AVM2 as the original value.
A line terminator between `throw` and its operand produces a source diagnostic.
Structured `try` supports ordered typed catches and `catch (value:*)`.
The generated ABC table covers the protected body, including calls, and
selects the first matching handler. A catch binding is local to its clause.
Nested catches and a throw from a handler preserve the surrounding exception
scope. Declare other locals before entering control bodies. A `finally`
clause runs once on normal completion, exception propagation, return,
break and continue. Nested clauses run from the innermost scope out. An abrupt
exit from a cleanup clause supersedes the pending exit.
[FIR lowering](../fir/v1/compiler/lower_exceptions.inc) ·
[Build and Debug exception test](../disVM/runtime/test_as3_project_playback.py)

Native AS3 Build and Debug accept `asinc function` on ordinary class
methods. For a method declared as `public static asinc function twice(n:Number):Number`
in class `Scores`, `Scores.twice(21)` returns a `flashvm.Task`. The declared
result type applies to the worker's return value. The call binds the typed
parameters and their defaults before starting the private method body through
`flashvm.Async.run`. Portable objects passed as arguments are copied into
the worker's heap. The owner can observe completion through the task's
`poll()` or `onDone()`. An instance method uses a bound worker entry.
Its receiver must be portable under the existing `Async.run` rules.
If an explicit argument is the receiver, both refer to the same worker copy.
The launcher passes up to seven values. A rest Array occupies one position
and can contain multiple arguments. Constructors and accessors are rejected.
A `public asinc function` at package scope has the same task result and
parameter contract. Import it by name and call it in an expression to
retain the `Task`. A separate statement `asinc observe(cell, 9);` launches
the imported package function or local callable named `observe` and
discards the result. The owner evaluates the callable before evaluating
up to seven explicit arguments. The owner retains a statement task through
completion even if collection runs immediately after launch.

Class methods and constructors can start an `asinc { ... }` block or create
an `asinc function(...)` expression. A block reads its used local bindings
when execution reaches it. An anonymous function retains the defining
locals, including after the method returns, and reads their current values
on each call. The launcher applies the declared parameter types, defaults,
and rest and returns a `Task`. It forwards up to seven formal values,
including the packed rest Array. The arguments and captures form one
graph in the worker. Use an explicit `Ref` to publish a change to an owner
cell. A standalone block discards its result. Inline tasks can contain
further task blocks and anonymous task functions. A task that uses `this`
or a `super` member keeps the lexical receiver as a bound worker entry.
The worker receives one copy of a portable receiver even when a captured
value also refers to it. `super` starts member resolution in the lexical base.
[Worker API](../flashVM/doc/ASINC_RUN.md#as3-in-swf-9) ·
[Build and Debug fixture](../flashVM/tests/fixtures/avm2/project/asinc/DefaultsDocument.as3)

A mutable local can be shared explicitly with `ref name`. The compiler
preserves its declared type and ordinary assignments address the same cell
as writes through `Ref.value`.
[Local reference types and lifetime](../flashVM/doc/AS_VARIABLE_REFS.md#as3-in-swf-9) ·
[Named activation slots in precompiled ABC](../flashVM/doc/AS3_REF_LEXICAL.md)

A project with an absolute entry path can resolve unopened package sources
through [compileproject](compileproject.md). The compiler resolves explicit
imports, qualified names and names from the same package. That includes
interfaces named in `implements`, their ancestors and class ancestors needed
by linked SWC code. It checks each
required public method against the class and its superclasses before emitting
ABC. Native interface signatures take `Number` parameters and return
`Number` or `void`. The resulting ABC supports typed calls from Flex. Number getters and
Number-to-void setters are supported in classes and interfaces.

Open a matching `.swlp` buffer beside the entry to include an authored timeline.
For example, build `StatefulDocument.as3` with `StatefulDocument.swlp` open in
the same directory. The plan supplies frames, scene names, labels and display-list
placements. An error in the plan names its editor. A build without a matching plan
creates one frame.

For a Flex library, place `Main.swc` beside `Main.as3`. Build and Debug
read the sibling through the current Dis namespace. Native callers can pass
named `.swc` snapshots to [compileproject](compileproject.md). Imports can call
public functions with `Number` parameters and result, including defaults and rest arrays.
The linked ABC can use its own classes and static initialization. A linked SWC
can supply embedded sprite symbols, shapes, morphs, bitmaps, text and fonts.
SWL keeps them distinct from the authored timeline's assets by remapping
their character IDs, including bitmap references in morph fills and character references in authored button states.
Archive errors name the SWC. Import and arity errors retain the authored source position.
[SWC selection](../linker/swl_link_swc_reachable.md) follows reachable DoABC
blocks and includes bindings for embedded resources. Reflective or computed
references that cannot be resolved during linking keep the complete library.
[SWC profile and fixture](../flashVM/tests/fixtures/avm2/README.md#flex-library-with-a-native-as3-project)

Debug uses the same sources and embeds `debugfile` and `debugline`. The
preview holds their exact text for the session, with source breakpoints and
stepping from the constructor into instance methods and imported functions.
Debug also records names for local constants and mutable locals, including
`Number`, `Boolean`, `*`, `String`, integer and class-typed bindings. The debugger
reads the same frame cell after an assignment. Names are emitted in the register range
of the ABC `debug` instruction. [Source regression](../flashVM/tests/avm2_project_locals.inc)
SWC methods retain their original ABC debug positions when the library includes
them. The source index includes the selected superclass and interface buffers.
Build and Debug accept trailing Number defaults in native package functions,
methods and constructors. A document constructor can use defaults for all
its parameters. The debug index includes the selected source ancestors behind
binary classes. Generic signatures remain open.

[Inheritance example](dis/examples/as3-inheritance/README.md) · [Timeline](../flashVM/tests/fixtures/avm2/project/StatefulDocument.swlp) · [Native call](compileproject.md) · [C99 service](../disVM/compiler/dvm_compile_as3_project.md)

## Build and package

Root graphical builds enable the service after building the matching FIR/linker:

```sh
./build-workspace.sh --projects desktop-ide --jobs 4
```

Workspace builds of `disvm-runtime` also build the matching FIR and SWL libraries. A
standalone runtime requires DVM_RUNTIME_COMPILER=ON and four explicit matching
paths: DVM_COMPILER_FIR_INCLUDE, DVM_COMPILER_FIR_LIB,
DVM_COMPILER_SWL_INCLUDE, DVM_COMPILER_SWL_LIB. Library directories contain
libfir1_source_api.a, libfir1_ir.a, libfir1_io.a and libswl_core.a. No build fetches
an unknown toolchain or silently compiles dependencies from sibling directories.
The C99 service can also be built independently with the same four paths:

```sh
cmake -S disVM/compiler -B build/compiler-service -DDVM_COMPILER_TESTS=ON \
  -DDVM_COMPILER_FIR_INCLUDE="$PWD/fir/v1/include" -DDVM_COMPILER_FIR_LIB="$PWD/build/fir" \
  -DDVM_COMPILER_SWL_INCLUDE="$PWD/linker/include" -DDVM_COMPILER_SWL_LIB="$PWD/build/linker"
cmake --build build/compiler-service
ctest --test-dir build/compiler-service --output-on-failure
```

The standalone frame compiler needs `DVM_COMPILER_AS2_VIEW_INCLUDE` pointing
to the directory containing `view.h`, `DVM_COMPILER_AS2_VIEW_LIBRARY` pointing
to the matching `libas2_view.a`, and `DVM_COMPILER_AS2_FRONTEND_LIBRARY` pointing
to the matching `libas2_frontend.a`. Without that SDK the Actions target
returns a backend availability error. The root editor build supplies it.

Packages record Fircompiler=ON/OFF in NATIVE-MODULES.txt. Enabled packages ship
compiler-service.dis/.sbl, idecompiler.dis/.sbl, interfaces, source, documentation
and the service archive. Disabling the capability removes installer-owned stale
tutorial/archive products. The ordinary worker module remains loadable and its
start reports unavailable. The compiler-enabled runtime links the named
compiler and its fallback interfaces into `disvm` at build time.

With `DVM_RUNTIME_COMPILER=ON`, building `disvm` also builds
`compiler-service.dis`, `build-panel.dis` and `artifact-export.dis`, including
their debug symbols and matching imported modules. These production targets stay
available when `DVM_RUNTIME_TESTS=OFF`; they are defined in
[CompilerModules.cmake](../disVM/runtime/cmake/CompilerModules.cmake).

## Active acceptance

With runtime tests enabled, `disvm_compiler_examples_jit` and
`disvm_compiler_examples_interpreter` run the three examples in separate temporary
directories, verify the logical paths in the exported symbols, and execute the
Dis compiled from the unsaved snapshot with result `42`.
The [test implementation](../disVM/runtime/test_compiler_examples.py)
needs Python only on the development host. Graphical compiler builds also expose
`disvm_desktop_workflow_jit` and `disvm_desktop_workflow_interpreter`: complete
headless desktop editing, save, build-console, thumbnail and dirty-close checks.
These checks use native owner threads; they do not exercise physical SDL input
or attach a debugger to a running target.

## Retained acceptance fixtures

The archived multi-case fixture creates 24 real artifacts: all four language profiles, both
optimization choices and all three formats. Host acceptance independently runs
CLI libraries, compares every artifact byte, compares complete source debug JSON,
executes every produced Dis and linked SWF, and checks exact result 42. Interpreter
and JIT run with quanta 1 and 2048; statistics distinguish dispatch and GC.

Actual workspace/worker channels test successful admission, a stale request that
never compiles, a failed new job retaining prior bytes, target changes, independent
artifact copies, rejection of late real compilation after an edit, and terminal
shutdown. The C99 fixture alternates 24 successful owned results with 32 clean
failures, tests double disposal and unavailable temporary staging. Relocated SDK
checks relink the C99 client against shipped archives and rerun native builds
without references to the original checkout. Physical ARM64/RV64 and debugger
attachment to an IDE build remain separate acceptance work.

These extensive historical registrations are currently archived, outside the
default native test set. Their sources remain available; the active checks above
do not claim this entire matrix.

The shared Math fix is published upstream and the host-only rewrite is retired.
Checked fetch precedes GC/quota; direct dispatch uses captured callback pointers.
See the pinned [synchronization record](../disVM/SYNC.md).

## Exact SWF target from Limbo

[Tutorial and contract](dis/examples/as3-target/README.md): Fircompiler.targetavailable and compileprojecttarget retain the result tuple and Dis VFS resolution. Idecompiler.as3target uses the existing Request.target cell, without changing the ADT or channel layout. Versioned API catalogue and graphical selection are separate.

[Native name catalogue gates](../disVM/compiler/dvm_as3_native_profile_minimum.md) shared by AVM2, the C99 service and generated help.
