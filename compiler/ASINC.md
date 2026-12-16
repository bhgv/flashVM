> Historical build notes. Commands for the retired embedded editor refer to the revision described here. For the current DesktopIDE, build `desktop-ide` and run `8.sh` from the repository root.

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

[AS1 View](as1/view/README.md) and [AS2 View](as2/view/README.md) both execute
on AVM1 and share the same emitter for `asinc`. Each command validates its
own source dialect. AS2 adds syntax such as classes and type annotations.
The executable View profile covers a subset of both languages.

`foo(...)` runs in the current thread. `asinc foo(...)` evaluates arguments
in that thread, launches the same function on a new OS thread and discards
its result. `asinc { ... }` starts when execution reaches it. Calling an
`asinc function` starts a worker and returns a task handle. The compiler
retains the definition scope of its lexical functions.
[The task guide](../flashVM/doc/ASINC_TASK.md) covers capture publication,
observing a binding with `onChangeVarAsinc`, polling and cancellation.

Native AS3 project Build and Debug lower `asinc function` on public package
functions and ordinary static and instance methods. Calls start a private worker body through
`flashvm.Async.run` and return `flashvm.Task`. The body keeps its declared
result type. The launcher applies defaults and forwards up to seven values,
including one Array when the method has a rest parameter. A bound method
and its explicit arguments share one worker snapshot. The statement
`asinc name(args);` launches an imported package function defined in the
project or a callable stored in a local variable. The owner evaluates the
callable, then its arguments, and discards the task handle after launch.
The statement task stays alive through completion. In a class method or
constructor `asinc { ... }` reads its used locals at launch, and
`asinc function(...)` holds the defining bindings and reads them at each
call. Both pass a value snapshot to the worker. Explicit `Ref` values keep
their live cell semantics. An inline task can launch another block or
anonymous task function. A task that uses `this` or a `super` member uses
a bound worker method and sends its portable receiver in the launch snapshot.
The general numeric FIR profile reports an
explicit semantic error at the five-byte prefix and preserves previous output.
The [compiler service guide](../ide/COMPILER-SERVICE.md) links to a runnable project.
The [Limbo task service](runtime/ASINC-TASKS.md) implements an independent
scalar task API.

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

The executable AVM1 profile transfers the changed bindings at frame or timer
boundaries and queues remote-change events on the receiving owner. It preserves
direct aliases among captured roots. Sharing unchanged storage through
copy-on-write and merging writes at nested object paths require additional
runtime work.

[Scalar publication prototype](runtime/ASINC-VIEWS.md).
