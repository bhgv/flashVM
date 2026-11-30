# `asinc` in the ActionScript toolchain

[Русский](ASINC.ru.md) · [Frame-free API](../flashVM/doc/ASYNC.md) ·
[Detached rendering](../flashVM/doc/RENDER_ASYNC.md)

The requested spelling is **asinc**. The Coco/R AS1/AS2/AS3 frontends recognize:

```actionscript
var count = 0;
asinc function update(value) { count = value; }
asinc { update(count + 1); }
var task = asinc { trace(count); };
var work = asinc function(value) { return value + count; };
```

The prefix is contextual: ordinary variables, calls, property names and functions
named `asinc` still parse. AS3 namespace attributes retain their ordinary syntax.
Comments/trivia may separate the prefix and body/function. Named class methods
are recognized in AS2/AS3. Syntax recognition does not perform capture analysis,
create tasks, evaluate bodies or emit executable closures.

## Executable profiles

AS2 view lowers named and anonymous detached functions, bare blocks and block
expressions to SWF. Functions run on invocation and blocks run when reached.
Each starts an independent FlashVM context on an OS thread. The compiler
analyzes free names and retains the definition scope.
[The task guide](../flashVM/doc/ASINC_TASK.md) covers capture publication,
observing a binding with `onChangeVarAsinc`, polling and cancellation.

The general numeric FIR profile reports an explicit semantic error at the
five-byte prefix and preserves the previous output. AS1 and AS3 currently
provide syntax recognition. The [Limbo task service](runtime/ASINC-TASKS.md)
implements an independent scalar task API.

## Actual drawing proof

[Native regression](../disVM/runtime/test_frame_free_drawing.c) posts a genuine
drawing callback, collects the pending callback roots, polls at a fixed monotonic
instant and checks that the previously empty clip now has actual contours. No
SWF frame-advance call occurs. It captures independent path commands, destroys
the VM, rasterizes those commands and compares every RGBA byte with ordinary
MovieClip rendering. This is an existing runtime API proof, not execution of the
new `asinc` syntax or proof of physical parallel ActionScript.

After configuring/building the editor runtime:

```sh
cmake --build build/workspace/disvm-editor --target disvm_frame_free_drawing_test
build/workspace/disvm-editor/disvm_frame_free_drawing_test
```

[Commented source fixtures](examples/asinc/README.md) explain parser-only use and
explicit executable-profile refusal.

## Capture storage

The executable AS2 profile transfers the changed bindings at frame or timer
boundaries and queues remote-change events on the receiving owner. It preserves
direct aliases among captured roots. Sharing unchanged storage through
copy-on-write and merging writes at nested object paths require additional
runtime work.

[Scalar publication prototype](runtime/ASINC-VIEWS.md).
