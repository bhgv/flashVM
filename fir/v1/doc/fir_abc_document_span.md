# fir_abc_document_span

[Русский](fir_abc_document_span.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/abc_program.c)

`fir_abc_document_span(output, entry, unit, declarations, providers, count,
optimize, source, first_line, last_line, diagnostic, error, capacity)`
has the stream, diagnostic and ownership contract of
[`fir_abc_document`](fir_abc_document.md). The two extra arguments are
inclusive one-based lines in the input source. With `source` set, the emitter
starts numbering at 1 on `first_line` and omits positions outside the span.
Pass 0 for both line limits to retain the original numbering. Pass NULL for
`source` to omit debug positions.

For example, the IDE adds a generated header before a MovieClip script.
It passes 2 as `first_line` and the last line of the script as `last_line`.
A debugger sees input line 2 as script line 1. Diagnostics still refer to the
input, so the caller can adjust them when displaying the script.
[Scene project compiler](../../../disVM/compiler/abc_project.c)

For several authored regions in one class, use [fir_abc_document_ranges](fir_abc_document_ranges.md).
