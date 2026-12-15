# fir_source_abc_class_debug

[Русский](fir_source_abc_class_debug.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/source_abc_module.inc)

`fir_source_abc_class_debug(input, entry, unit, declarations, error, capacity,
diagnostic)` stages native AS3 project FIR for a source debugger. The function
is provided by `fir1_source_api` and uses `fir1_io`. It accepts the same streams,
declarations and diagnostics as [fir_source_abc_class](fir_source_abc_class.md).
The caller owns the streams and declaration storage. Serialize this call
with other source parser calls. It returns 1 on success. On failure it releases
staged member streams and reports the first available diagnostic within
`capacity`.

The marked FIR uses private frame cells for local bindings with source names,
including `Number`, `Boolean` and local constants. Pass the staged FIR and a
source path to [fir_abc_document](fir_abc_document.md). The ABC emitter attaches
the names to cells in the register range of the `debug` instruction. Inspecting
a name at a breakpoint reads the current cell without evaluating an expression.
[Playback test](../../../flashVM/tests/avm2_project_locals.inc)
