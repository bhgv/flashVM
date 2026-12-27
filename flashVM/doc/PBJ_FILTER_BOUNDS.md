# PBJ filter bounds C API

[Русский](PBJ_FILTER_BOUNDS.ru.md) · [Header](../include/flashvm/pbj_filter.h) · [Implementation](../src/capi/pbj_filter.c) · [Example](../examples/embedding/pbj_filter/README.md) · [AS3 adapter](AVM2_SWF10_SHADER_FILTER.md)

```c
FVM_Result fvm_pbj_filter_bounds(uint32_t width, uint32_t height,
    const FVM_PbjFilterExtensions *extensions, FVM_PbjFilterBounds *out);
```

The function is independent of VM, GC and display backend. Pass nonzero source bitmap dimensions and four signed extensions in left, top, right, bottom order. On success the output is a rectangle relative to bitmap origin: x = −left, y = −top, width = width + left + right, height = height + top + bottom. Negative sizes are preserved. Double arithmetic is exact for all uint32/int32 arguments and cannot overflow in signed arithmetic. Invalid arguments leave the output unchanged.

This is geometry, not an allocation or image filter. Extreme historical wrapping remains unverified. Interpreter and native JIT call the same AS3 adapter and C function. See [test](../tests/pbj_filter.c).

## Result region clipping

`fvm_pbj_filter_region(source_width, source_height, dest_width, dest_height, x, y, out)` computes a source window offset and corresponding destination origin for a signed int32 translation. Dimensions are uint32; no intersection returns a zero region. Invalid size/pointer leaves out unchanged. It does not access pixels; the caller owns buffers and row publication.

For actual filter application use [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.md) to preserve source-local coordinates and obtain the visible output window.

See [fvm_pbj_filter_render_rgba8](FVM_PBJ_FILTER_RENDER_RGBA8.md) for complete native filter execution over RGBA using private scratch buffers.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_filter_bounds` | function | [include/flashvm/pbj_filter.h:40](../include/flashvm/pbj_filter.h#L40) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_region` | function | [include/flashvm/pbj_filter.h:64](../include/flashvm/pbj_filter.h#L64) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `FVM_PbjFilterBounds` | struct | [include/flashvm/pbj_filter.h:21](../include/flashvm/pbj_filter.h#L21) |
| `FVM_PbjFilterExtensions` | struct | [include/flashvm/pbj_filter.h:14](../include/flashvm/pbj_filter.h#L14) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
