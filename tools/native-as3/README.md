# Native AS3 movie builder

For the [projective rendering tests](../../flashVM/doc/AVM2_SPATIAL_RENDER.md), CTest compiles original AS3 scenes without Flex. The [GraphicsPathCommand check](check_graphics_gate.py) first verifies that targeting SWF 9 fails without replacing a valid SWF 10. It then changes the version byte of the temporary movie to test runtime rejection of the same ABC in both engines. A separate SWF 10 trace checks the accepted class.

**0.3051.** The [implicit receiver example](../../flashVM/tests/fixtures/avm2/demo/ImplicitReceiverMovie.as) uses previously declared instance fields, inherited display properties, a later instance method, loop-local arrays and a parameter hiding a field. Asset callbacks can refer to an instance method by name. Imported functions and local callables retain their usual lookup. Static methods cannot borrow an instance. A boxed declaration inside a block belongs to that lexical block in this compiler profile.

Direct imports of getTimer (no arguments), getDefinitionByName, getQualifiedClassName and getQualifiedSuperclassName (one argument each) are checked as package functions in flash.utils. They cannot serve as class types. The [bitmap regression](check_bitmaps.py) also checks rejection of missing members, writes to constants, wrong arity, leaked block bindings and output replacement on errors.

The [bitmap comparison example](../../flashVM/examples/actionscript/bitmap_compare/CompareMovie.as) covers a 2049-pixel row with one untouched block. Run `ctest -R as3_compare --output-on-failure` in the FlashVM build directory after building `flashvm_tests_avm2_timeline` to check SWF 9, SWF 43 and AIR 51 with both FIR settings.

Use `Vector.<Number>(values)` to convert a single array or vector in a SWF 10 or later document. The compiler resolves the element class before evaluating the argument once. An immediate index or property access reads the converted result. The SWF 9 target rejects the implicit factory and fully qualified SWF 10 classes even without an import. [Examples and tests](../../flashVM/examples/actionscript/swf10_projective_mesh/README.md) cover numeric, wildcard and reference elements.

Select an AIR root with `--air-swf-version 44`, `50` or `51`. Version 44 selects AIR 33.1. The target flags are mutually exclusive. The default stays Player SWF 9. This produces an uncompressed root movie containing ABC 46.16. Application installation requires separate descriptor, resources and signing.

```sh
build/native-as3/native-as3-movie --air-swf-version 51 build/bytes.swf flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as
python3 tools/native-as3/run_trace.py --compiler build/native-as3/native-as3-movie --runner build/player/flashvm_tests_avm2_timeline --air-swf-version 51 --require-jit flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as
```

Run from the root after building the compiler in build/native-as3 and the flashvm_tests_avm2_timeline target in build/player. The first command builds the root. The second recompiles the [example](../../flashVM/examples/actionscript/air51_bytes/AirBytesMovie.as) in both FIR modes and compares trace output with the adjacent text file. Omit `--require-jit` on hosts without JIT. The [profile test](check_air.py) rejects mismatched versions even with a valid payload.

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
`--swf-version N` to select an uncompressed SWF from 9 to 43 and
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
