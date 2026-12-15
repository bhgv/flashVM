# dvm_compile_as3_project_sources

[Русский](dvm_compile_as3_project_sources.ru.md) · [Declaration](compiler_engine.h) · [Implementation](abc_project.c)

Include `compiler_engine.h` and link the DisVM compiler service.
`dvm_compile_as3_project_sources(sources, count, optimize, debug, resolve, user, output)`
adds an optional source provider to [dvm_compile_as3_project](dvm_compile_as3_project.md).
The compiler checks explicit source snapshots and SWCs before asking for a
missing declaration. It follows references from the entry and from the
selected dependencies, including a source ancestor of a binary superclass.

| Parameter | Meaning |
| --- | --- |
| `sources`, `count` | Ordered source, scene and SWC snapshots. The entry is item zero. All snapshots, including discovered files, share the nine-input limit. |
| `optimize`, `debug` | Zero or one. Debug emits source locations and a copied index of the selected source text. |
| `resolve`, `user` | Synchronous optional `DvmAs3Resolve` and its borrowed state. The callback receives the entry declaration name, or an empty string for a script, and the exact missing name. Set the output snapshot and return 1, return 0 for absence, or return -1 for a read failure. |
| `output` | Caller-owned result, including owned movie and debug buffers on success. Release them with `dvm_compile_dispose`. |

Keep all returned snapshot paths and bytes readable until the build returns.
Each discovered file is limited to 64 KiB and must declare the name that was
requested. A located parse error retains that file's path. Errors reading a
dependency are reported at the reference.

Serialize the build with other accesses to the FIR source parser. The callback
runs between parser invocations and may block. The [Dis native module](../../ide/compileproject.md)
provides a resolver for its captured workspace namespace.
