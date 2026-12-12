# Debugging ABC in SWF 9

[Русский](AVM2_SOURCE_DEBUG.ru.md) · [SWF 9 completion plan](SWF9_COMPLETION.md)

The verified ABC plan retains byte offsets and the positions encoded by
`debugfile` and `debugline`. The interpreter and JIT publish the same
positions before each covered instruction. A live frame exposes its
arguments, registers and bytecode. A generated frame also exposes the
machine-code range. The crash report copies positions for the faulting
method and suspended callers. [Frame implementation](../src/avm2/debug_frame.cpp) ·
[Live frame API](../include/flashvm/debug.h)

Use the [ABC source breakpoint API](../include/flashvm/source_debug.h) on the
context owner with the exact `debugfile` name and one-based line. The call
copies the name and installs or clears the breakpoint independently of the
currently loaded movie. A zero line, empty path, invalid context or flag
returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Allocation failure returns
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Callbacks run at a rooted instruction boundary. The
returned source position borrows the filename for the lifetime of the
activation. ABC source positions have module ID zero, and their source
text is unavailable. The path is the spelling supplied by the compiler,
including any separators used by Flex. [Point handling](../src/jit/breakpoint.cpp)

Dis IDE Debug compiles a scalar AS3 editor buffer to SWF 9 with source
marks. The isolated guest maps the embedded `editor.as3` positions to
source unit 1 of the frozen editor snapshot. It uses the current execution
mode and accepts line breakpoints, source step and next. Conditional line
breakpoints and named locals from the scalar compiler remain open. [Compiler entry](../../disVM/compiler/engine.c) ·
[Native guest](../src/core/movie_debug/player_preview_debug_run.cpp)

The [source-only fixtures](../tests/fixtures/avm2/README.md#memory-loader-and-source-debugging)
cover a Flex constructor, a nested method and an exception. The Coco/R film
checks line breakpoints on a loop backedge. The same test opens it through
the IDE guest entry and verifies the stopped source unit and line.
[Playback test](../tests/avm2_source_debug.cpp)

Flex ABC can carry register names in its `debug` records. During a stop,
[fvm_crash_local](../include/flashvm/crash.h) reads the names and values
in the current and suspended caller frames.
[fvm_debug_register_name](../include/flashvm/source_debug.h) looks up a
register by bytecode offset. Names are borrowed during the stop. Coco/R
currently emits files and lines in its embedded debug data.
[Register lookup](../src/avm2/debug_frame.cpp) · [Nested call fixture](../tests/avm2_source_debug.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
