# dvm_compile_as3_project

[Русский](dvm_compile_as3_project.ru.md) · [C declaration](compiler_engine.h) · [IDE service](../../ide/COMPILER-SERVICE.md#as3-projects)

Link editor snapshots into one SWF 9 without a host subprocess or filesystem
lookup. Call `dvm_compile_as3_project(sources, count, optimize, debug, output)`
from `compiler_engine.h` with `disvm_compiler_engine`.

| Argument | Meaning |
| --- | --- |
| `sources`, `count` | Borrowed array of 1–128 snapshots with distinct UTF-8 paths. The first is the entry script or class. Later AS3 snapshots offer package functions and authored classes. Each AS3 source can hold up to 2 MiB. A matching `.swlp` snapshot can hold up to 32 MiB. A `.swc` library snapshot can hold up to 4 MiB. |
| `optimize` | 0 preserves FIR, 1 runs the verified optimizer before emitting ABC. |
| `debug` | 0 emits a movie, 1 also embeds ABC locations and returns the frozen project source index. |
| `output` | Required writable result. Dispose it before reuse with `dvm_compile_dispose`. |

The entry's transitive imports, superclasses and interfaces determine the link
set. A class can implement methods and Number accessors of interfaces from
other source snapshots. The compiler resolves
`Object`, `Sprite`, `MovieClip` and `SimpleButton` from the player.
A class extending `SimpleButton` can bind to an authored `DefineButton2` through SymbolClass.
A display entry whose constructor can be called without explicit arguments
binds its document QName through `SymbolClass`. Trailing Number defaults
can supply all constructor parameters.
An included `.swlp` snapshot with the entry's directory
and filename stem supplies the timeline. Otherwise the linker emits one
SWF 9 frame. Explicit [SWC libraries](../../linker/swl_link_swc_project.md)
provide `Number` package functions with required, optional and rest parameters.
Their lazy blocks precede authored code and supported resources get fresh
dictionary IDs. The debug index contains the selected
source snapshots.
The result stage and
diagnostic identify failures. Successful buffers are caller-owned and
limited to 2 MiB each. Serialize with the other compile-service calls
that use the generated FIR parser. The call waits for compilation and
does not retain the input snapshots.

[Dis acceptance program](../../ide/dis/examples/as3-inheritance/README.md)

[Exact SWF9–24 output and FWS/CWS/ZWS](dvm_compile_as3_project_ex.md).
