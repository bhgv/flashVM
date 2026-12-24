# Fircompiler.compileproject

[Русский](compileproject.ru.md) · [Module](../disVM/module/fircompiler.m) · [Compiler service](COMPILER-SERVICE.md#as3-projects)

The native Dis module compiles an AS3 script or document class, its authored
display superclasses and imported package functions from copied editor snapshots.

`compileproject(optimize, debug, source, path, files)` borrows the
entry bytes, its logical path and the array of `(path, bytes)` library
candidates for the call. A nil path uses the default editor name.
Use absolute distinct paths for the library candidates. Set `optimize` to 0
or 1. Set `debug` to 0 for an ordinary build, to 1 for the frozen debugger
index, or to `Fircompiler->ListSources` for the SWF's source paths.
Debug currently expects unoptimized input. The source list begins with
`PATHS1` and contains one hex-encoded UTF-8 path per following line.
File counts and byte budgets follow [the C service](../disVM/compiler/dvm_compile_as3_project.md).

With an absolute entry path, the compiler resolves missing `pkg.Item`
through the current Dis namespace as `pkg/Item.as3`, then `pkg/Item.as`.
The search starts in the entry's directory. It removes the trailing package
components when the directory already matches the entry package. Given
`/project/app/Main.as3` in package `app`, it looks for `/project/pkg/Item.as3`.
Explicit snapshots and SWCs take priority. Dependencies discovered through
later imports use the same source root. Debug preserves each discovered path
and snapshot. [Source provider API](../disVM/compiler/dvm_compile_as3_project_sources.md)

A `.swlp` snapshot with the same logical directory and stem as the `.as3`
entry supplies the SWF 9 timeline. The debug index contains the executable
source snapshots. A malformed scene plan reports that plan's logical path.
[SWLP1 and ABC](../linker/swl_link_abc_scene.md)

Named `.swc` snapshots can contain code and resources built for Player 9. Pass
an archive up to 4 MiB as one tuple in `files`. The compiler checks imports
of `Number` package functions against required, optional and rest parameters
and links their lazy blocks and supported resources.
The aggregate budget for named input snapshots is 8 MiB.
[SWC link profile](../linker/swl_link_swc_project.md)

An authored signature may end in `...items`. Coco/R records the remaining
arguments in their own Array register. The signature can have fixed and
defaulted parameters before rest. Build and Debug check rest on overrides,
interface implementations and base constructor calls. Eight arguments per
statically written call remain the native source compiler's limit.
[AS3 source fixture](../flashVM/tests/fixtures/avm2/project/DefaultsDocument.as3)

The returned tuple uses the same stage, artifact, debug, diagnostic
and source coordinates as `compile`. A successful debug result carries
the frozen source index. On failure both byte arrays are nil, and an
error in a dependency reports its path. Only the calling resident waits.
The workspace worker retains revision admission and owns launch decisions.
