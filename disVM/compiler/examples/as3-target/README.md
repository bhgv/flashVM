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

## Native 3D geometry with the source compiler

[GeometryDocument.as3](GeometryDocument.as3) imports `Vector3D`, constructs two points, and uses a fully qualified `flash.geom.Matrix3D` without an import. The default matrix is identity; `transformVector` retains the second point's coordinates. The native `dotProduct` gives `2×1 + 3×4 + 4×7 = 42`. The trace is checked, not supplied by the compiler or runner. Both optimization options and each supported encoding are exercised by the same commands above. SWF 9 must report a source diagnostic before dependency lookup; SWF 10–13 admit the two names, with both real AVM2 engines replaying the SWF 13 output. Generic vectors (`Vector.<T>`) and static member signature validation are not provided by this example. See [the class profile contract](../../dvm_as3_native_profile_minimum.md) and [source binding](../../../../fir/v1/compiler/source_project.c).
