# Native AS3 compiler: exact SWF output

[Русский](README.ru.md) · [C API contract](../../dvm_compile_as3_project_ex.md)

[TargetDocument.as3](TargetDocument.as3) is a MovieClip document that calls
[answer.as3](answer.as3) and traces 42. The
[TargetDocument.swlp plan](TargetDocument.swlp) authors two frames with a
W contour and placement. The service compiles actual sources with its own
Coco/R/FIR. The resolver discovers demo.answer from a snapshot; the debugger
index is checked against the call without resolver.

Build the C99 service according to [its instructions](../../README.md),
enabling DVM_COMPILER_TESTS. From its build directory:

```sh
ctest -V -R '^disvm_as3_target$'
```

For playback with an enabled SWL ZWS SDK, build flashvm_tests_avm2_zws
from FlashVM with JIT and image codecs; run from the project root
(adjust paths to the build directories):

```sh
python3 disVM/compiler/tests_as3_target_playback.py --compiler build/disvm-compiler/disvm_as3_target --runner build/vm/flashvm_tests_avm2_zws
```

The test generates temporary SWFs, compares decoded bodies, executes
the document in interpreter/JIT, checks frames, trace, GC and failed-load
rollback. Without ZWS the C API checks clean rejection. No generated
SWF/ABC files are added to Git.

The C service tests exact SWF9–43 and independent playback of SWF13–43 in all three encodings.

## AS3 nullish coalescing and conditional member reads

The project compiler emits lazy branches for `??` and public `?.` reads and calls, preserving false, zero and empty strings.

The [second document](nullish/TargetDocument.as3) tracks the calls of [demo.answer](nullish/answer.as3). The [playback test](../../tests_as3_target_playback.py) checks exactly four calls among 20 trace entries with both optimization settings. Use the same three logical filenames as the original example. The extra source syntax is lowered before linking, with no change to valid target versions.
