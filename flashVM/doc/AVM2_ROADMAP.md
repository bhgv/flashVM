# SWF 9, AVM2 and AS3 roadmap

[Русский](AVM2_ROADMAP.ru.md) · [Main FlashVM roadmap](ROADMAP.md) · [Current ABC profile](SWF_DOCUMENT_METADATA.md#abc-container)

The goal is to play ordinary AS3 SWF 9 movies, build and debug them in Dis IDE, and make FlashVM extensions available from AS3. AS3 is the source language, ABC is the bytecode format, and AVM2 executes it. Player compatibility and extension parity have separate acceptance criteria. Each stage reuses FlashVM values and GC, the SWF timeline and renderer, and existing native resources and host services. [SWF 9 specification](https://www.mobilefish.com/download/flash/swf_file_format_spec_v9.pdf) · [Adobe AVM2 Overview](https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf)

## Starting point

| Area | Verified in v0.2063 |
| --- | --- |
| SWF 9 with AS1/AS2 | FWS and CWS loading and AVM1 frame actions. |
| SWF 9 with AS3 | Eager ABC on root frames, named methods and slots within one script, scalar signatures, optional parameters, recursion and `trace`. A Flex document class can start from lazy ABC, construct the live root and access its supported properties. |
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

- Add domains scoped to the loaded SWF. Link definitions across ABC blocks and scripts, distinguish public and private names, and cover eager and lazy initialization, including ordering and reentry.
- Bind resource classes from `SymbolClass` and load external SWFs through the existing VFS and movie loader. Preserve VM selection for each movie. Unloading releases its domain, timeline, listeners and GC roots.
- **Acceptance.** Two ABC blocks in one movie resolve a shared dependency. Unused lazy blocks produce no effects. A nested SWF starts and is replaced through VFS, and equal private names in distinct movies remain independent. Test mixed AVM1/AVM2 sessions, failed loading and unload.

## 3. Language semantics and bytecode verification

- Extend verification to track types across control flow and exception handlers. Cover function calls, closures and captures, classes and interfaces, accessors, dynamic properties, arrays, conversions, comparisons, arithmetic and `try/catch/finally`. Track remaining opcodes and Flash Player 9 classes in the compatibility matrix.
- Root future values and captures through the common background GC. Share the work budget and C ABI handlers across nested calls in both execution modes. Verify initialization order and error handling before publishing partial state.
- **Acceptance.** Compare externally compiled samples against the chosen reference for results, effect ordering and diagnostics. Reject malformed indices, types and branches. Exercise collection, an exception from a nested call and budget exhaustion.

## 4. Display and events

- Bind AS3 `DisplayObject`, `Sprite`, `MovieClip`, `Stage` and `Graphics` to the existing scene tree, timelines, geometry and rasterization. Add frame events, input, event phases, listener registration and removal. Expand graphics, text and sound against the SWF 9 matrix.
- **Acceptance.** A document class draws a shape, changes it on `ENTER_FRAME` and responds to a click. Compare pixels and event order. A nested clip advances its own timeline. Unloaded listeners receive no further events.

## 5. FlashVM extension parity

| Area | Reuse and acceptance |
| --- | --- |
| Tasks and async calls | Connect AVM2 closures to the existing `Async.run`, `asinc` and native worker threads. Verify by-value captures, results, errors, cancellation, waiting and termination on movie unload. |
| Live variables | Adapt AVM2 slots and fields to existing shared cells and revision checking. Verify writes from other tasks or DisVM, conflicting writes, target deletion and reference lifetimes. Context heap pointers stay local. |
| Tables, channels and mutexes | Complete bindings and structured transfer, queues, `NOWAIT`, tokens and cancellation of waits. Test exchange among AVM1, AVM2 and Limbo/Dis, channel close and mutex cleanup on task exit. |
| StyxRPC, VFS and remote launch | Reuse existing mounts, call exports, permissions and codecs. Test launching AVM2 from Dis, invoking an existing Dis service from AVM2, denial, cancellation and disconnect. Protocol changes require both directions with DisVM and the standalone libstyxrpc SDK. |

[`asinc` tasks](ASINC_TASK.md) · [Task VFS](ASINC_VFS.md) · [Live references](AS_VARIABLE_REFS.md) · [StyxRPC SDK](../../lib/styxrpc/README.md)

## 6. Compiler, linker and Dis IDE

- Develop the current AS3 frontend into a checked program representation and ABC emitter. Reuse its grammar, diagnostics and applicable passes while preserving AS3 semantics. The linker packages SWF 9 with `DoABC`, `SymbolClass` and resource linkage.
- Connect IDE Compile, Test and Debug to buffers and VFS. Feed ABC source locations to the existing source tabs, breakpoints, stepping, stack, Watch and console. Apply rebuilds and restarts the application while retaining breakpoints, open sources and watches.
- **Acceptance.** An unsaved AS3 project builds in memory and runs in the IDE. Debug stops in the constructor and a task, lists locals for the selected frame, and stops in changed source after Apply. Check extension syntax and the same workflow with an attached player.

[AS3 compiler](../../compiler/as3/README.md) · [SWL linker](../../linker/README.md) · [Debugger interface](../../ide/DEBUGGER.md)

## 7. SWF 9 acceptance and performance

- Maintain a Flash Player 9 matrix of tags, opcodes and APIs with versions, tests and known discrepancies. Keep source and reproducible builds for external samples. Test real movies, playback and debugging, mixed movies and existing AVM1 regressions. Record results with and without StyxRPC and for each tested platform and graphics configuration.
- Maintain native parity on x86, x86-64, ARMv7, ARM64, RV32 and RV64 as ABC coverage grows. Exercise branches, calls, exceptions, GC and debugger stops in both modes. Profile hot paths before optimizing.
- **Release criterion.** Each claimed SWF 9 feature has a reproducible test and documented API boundaries. Claim full compatibility after closing the matrix and running an independent SWF corpus.

Stage 2 is the next batch. Extend class resolution across blocks of the same
movie and defer initialization until a definition is actually used.
