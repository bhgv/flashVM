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
mode and accepts conditional line breakpoints, source step and next.
Conditions read named registers and existing data, including public fields
stored directly in authored ABC objects. Accessors are unavailable to the
condition evaluator. A condition using
`$return` evaluates the actual result at a mapped ABC return, after result
coercion and before the frame unwinds.
[Condition API](FVM_DEBUG_SET_ABC_SOURCE_CONDITION.md) · [Compiler entry](../../disVM/compiler/engine.c) ·
[Native guest](../src/core/movie_debug/player_preview_debug_run.cpp)

Coco/R marks registers that hold a compiler-generated `Ref`. Local
inspection and conditions read the variable's stored value while the
cell is private to the frame's VM. Conditions treat a cell backed by
a shared lease as unavailable. [Live local references](AS_VARIABLE_REFS.md#as3-in-swf-9)

The [source-only fixtures](../tests/fixtures/avm2/README.md#memory-loader-and-source-debugging)
cover a Flex constructor, a nested method and an exception. The Coco/R film
checks line breakpoints on a loop backedge. The same test opens it through
the IDE guest entry and verifies the stopped source unit and line with one
false condition and one matching condition. The Flex test also checks an
invalid condition replacement and stops using named locals and `$return`.
Run `flashvm_tests_avm2_source_debug --conditions DebugMovie.swf` to check
only the conditions in both execution modes without starting a preview guest.
[Playback test](../tests/avm2_source_debug.cpp)

Flex ABC can carry register names in its `debug` records. During a stop,
[fvm_crash_local](../include/flashvm/crash.h#L107) reads the names and values
in the current and suspended caller frames.
[fvm_debug_register_name](../include/flashvm/source_debug.h#L93) looks up a
register by bytecode offset. Names are borrowed during the stop. Native AS3
Debug builds can emit local names alongside the embedded files and lines.
[Register lookup](../src/avm2/debug_frame.cpp) · [Nested call fixture](../tests/avm2_source_debug.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_crash_local` | function | [include/flashvm/crash.h:107](../include/flashvm/crash.h#L107) |
| `fvm_debug_register_name` | function | [include/flashvm/source_debug.h:93](../include/flashvm/source_debug.h#L93) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
