# fir_abc_document_ranges

[Русский](fir_abc_document_ranges.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/abc_document_ranges.inc)

`fir_abc_document_ranges(output, entry, unit, declarations, providers, count,
ranges, range_count, diagnostic, error, capacity)` uses the streams,
declarations, errors and serialization contract of
[`fir_abc_document`](fir_abc_document.md).

Pass `range_count` sorted, disjoint ranges using `FirAbcSourceRange`. Each
range borrows a source path and inclusive one-based input lines. Each generated
method or closure uses the range of its first authored source position. Debug
lines count from one within that range. Generated methods without an authored
position have no source location. The function borrows the ranges and paths
until it returns and emits unoptimized code.

The scene compiler uses it when multiple scripts belong to one MovieClip
timeline. [Scene source index](../../../disVM/compiler/abc_project_index.inc)
