# fvm_pbj_float_rgba8_region

[Русский](FVM_PBJ_FLOAT_RGBA8_REGION.ru.md) · [Filter geometry](PBJ_FILTER_BOUNDS.md) · [Tutorial](../examples/embedding/pbj_rgba/README.md)

## Purpose

Publish a rectangular portion of a computed PBJ float grid into an existing
straight RGBA8 surface, including surfaces with padded rows. The geometry
can come from [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.md).
Only the visible intersection is changed. The operation verifies every
visible sample before writing any destination byte; the rest of the image
and the padding are preserved.

## Syntax and parameters

Include [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h) and link the
FlashVM C PBJ implementation or the FlashVM library.

```c
FVM_Result fvm_pbj_float_rgba8_region(
    const float *cells, size_t cell_count,
    size_t grid_width, size_t grid_height, unsigned int channels,
    int transparent, const FVM_PbjFilterRegion *region,
    FVM_RasterSurface *surface, size_t rgba_count);
```

| Parameter | Meaning |
| --- | --- |
| cells | Packed input float array, non-null. |
| cell_count | Exact grid_width × grid_height × channels; byte size must be representable. |
| grid_width, grid_height | Positive grid extents in samples. |
| channels | 3 (RGB) or 4 (RGBA). |
| transparent | Zero forces alpha 255; nonzero uses the input alpha for RGBA. RGB is always opaque. |
| region | Non-null rectangle of source_x/y (grid columns/rows), dest_x/y (surface pixels), width and height (matching sample/pixel extents). Both rectangles must fit. All six zero fields denote a no-op. |
| surface | Non-null mutable [FVM_RasterSurface](../include/flashvm/raster.h#L16), positive extents and stride ≥ width × 4, non-null pixels. |
| rgba_count | Available writable bytes at pixels, at least (height - 1) × stride + width × 4. |

Every visible finite input cell is clamped to [0,1] and rounded to the nearest
byte, ties upward, including checking alpha if ignored. Nonfinite cells
outside the region are not interpreted. No optional parameters or defaults.

## Result and lifetime

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): rectangle copied, or canonical empty rectangle with otherwise
  valid data and surface. The rest of the destination is unchanged.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid pointer, capacity, overflow, rectangle,
  channel count or nonfinite visible cell; destination unchanged.

No allocation, blocking, callbacks, VM references or backend dependence.
Source and output must not overlap; the caller owns valid storage and must
exclude concurrent modifications. The caller admits work and memory in
advance, or uses private staged output when cancelling between tiles. This
routine is available to both C90 and C++98 callers. BitmapData still uses
its existing separate alpha-rounding and publication rules; this routine
does not perform scene compositing or execute PBJ.

## Example

See the [C tutorial](../examples/embedding/pbj_rgba/main.c), which writes a
two-pixel vertical grid into the middle column of a padded image. Choose a
region with source_x/y = 0/0, dest_x/y = 1/0, width = 1, height = 2.
The outer columns and row padding stay untouched.

Related: [fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.md),
[fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.md),
[implementation](../src/capi/pbj_rgba.c), [tests](../tests/pbj_rgba.c),
[ShaderFilter](AVM2_SWF10_SHADER_FILTER.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `FVM_PbjFilterRegion` | struct | [include/flashvm/pbj_filter.h:47](../include/flashvm/pbj_filter.h#L47) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
