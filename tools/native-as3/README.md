# Native AS3 movie builder

[Русский](README.ru.md) · [Compiler contract](../../disVM/compiler/dvm_compile_as3_project_ex.md)

`native-as3-movie` reads one ActionScript 3 entry source and its explicit
dependency snapshots. It uses the same native project compiler as
DesktopIDE and emits an uncompressed SWF with the document class and its
dependencies. Coco/R generates the source parser in C. FIR compiles the
code and SWL packages the movie.

The Linux player builds a host executable automatically for its
[private file window](../../flashVM/doc/LINUX_SWF_FILE_WINDOW.md). The IDE
uses the library it already links to assemble its
[standalone widgets](../../ide/widgets/README.md).

## Build and invoke

From the repository root, build with CMake and a host C compiler.

```sh
cmake -S tools/native-as3 -B build/native-as3 -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-as3 --target native-as3-movie
build/native-as3/native-as3-movie output.swf Entry.as3 Dependency.as3
build/native-as3/native-as3-movie --swf-version 10 --no-optimize output.swf Entry.as
```

After any options, supply the output, the entry source and each dependency
source. The default is SWF 9 with optimization enabled. Use
`--swf-version N` to select an uncompressed SWF from 9 to 17 and
`--no-optimize` to disable FIR optimization. The tool uses the compiler's
existing source and project budgets, prints a compiler diagnostic on
failure and exits nonzero. Its output uses the compiler's default stage.
The file window and widget scripts set their own stage rectangles while
preserving the compiled tags.

A player build can use a previously built executable through
`-DFVM_NATIVE_AS3_COMPILER=/absolute/path/to/native-as3-movie`. For a Linux
cross-build, run the movie compiler on the build host.

## Run a source fixture

`run_trace.py` builds an AS3 movie with and without FIR optimization, then
passes it and the adjacent `.trace.txt` to an AVM2 test executable. The
test executable verifies the interpreter and JIT results. The network
acceptance uses `--require-jit` to require reported native entries.
