# as1_viewc

[Русский](README.ru.md) · [ActionScript task guide](../../ASINC.md)

`as1_viewc source.as output.fir` validates an AS1 source file and emits FIR
1.0 for the AVM1 backend. It shares the executable View grammar with
`as2_viewc` and marks the result as AS1. The input is UTF-8, up to 16 KiB.
The output is a file of textual FIR, up to 64 KiB. Both paths are required.

The command returns 0 after writing the result, 1 for an input, profile or
output error, and 2 for incorrect arguments. A compile error leaves an
existing output file intact. The command performs compilation. Thread
launches happen when FlashVM runs the linked SWF.

## Build and use

The repository workspace builds and packages the command with
`./build-workspace.sh --projects as1,fir,linker`. An AS1-only checkout can
build `as1_parse` with Coco/R. To include `as1_viewc` in that checkout, pass
`-DAS1_AVM1_VIEW_ROOT=/path/to/compiler/as2/view` along with the usual Coco/R
SDK paths. The shared source directory uses its adjacent `../frontend`
generator script. The AS1 compiler links the AS1 syntax frontend.

```sh
as1_viewc source.as output.fir
fir1 check output.fir
fir1 object output.fir output.swo
swl link output.swf output.swo
```

In the executable profile, `foo(...)` calls a function in the current thread,
`asinc foo(...);` discards its result after launching the body in a new OS
thread, and `asinc { ... }` launches a block when reached. An
`asinc function` starts a thread when invoked and returns a task handle.
Use FlashVM with the `Async` runtime installed. The View profile supports
function bodies, assignments, arrays, braced `if` and `while`, and calls with
up to eight arguments. General AS1 syntax coverage belongs to `as1_parse`.
