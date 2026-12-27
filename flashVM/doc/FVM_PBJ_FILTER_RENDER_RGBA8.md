# fvm_pbj_filter_render_rgba8

[Русский](FVM_PBJ_FILTER_RENDER_RGBA8.ru.md) · [PBJ filter geometry](PBJ_FILTER_BOUNDS.md) · [Runnable C tutorial](../examples/embedding/pbj_filter_render/README.md)

## Purpose

Run a compiled finite Pixel Bender CPU program over a native RGBA8 image.
Use this independent filter service for a host-side image or a future
detached display-list raster layer: it never calls ActionScript or needs a
VM object. The primary source is snapshotted, the full extended output is
evaluated in private float storage, and then only the visible intersection
is published. Source and destination may alias, even with different pitches.
It uses straight RGBA, not BitmapData's additional alpha-rounding rules.

## Syntax

Include [flashvm/pbj_filter_render.h](../include/flashvm/pbj_filter_render.h)
and link with the FlashVM PBJ C implementation or the library.

```c
FVM_Result fvm_pbj_filter_render_rgba8(
    const FVM_PbjFilterRender *request,
    const FVM_RasterSurface *source, size_t source_bytes,
    FVM_RasterSurface *destination, size_t destination_bytes,
    float *source_cells, size_t source_count,
    float *output_cells, size_t output_count);
```

| Argument | Meaning |
| --- | --- |
| request | Non-null filter settings (below). |
| source, destination | Read-only and writable raster descriptors respectively; positive pixel dimensions, non-null pixel buffers, straight RGBA8; stride at least width × 4 bytes. |
| source_bytes, destination_bytes | Accessible bytes, at least (height - 1) × stride + width × 4 for each surface. |
| source_cells, source_count | Private writable snapshot, exactly source width × height × 4 floats. |
| output_cells, output_count | Private writable result, exactly extended width × height × plan output arity floats. Compute extents with [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.md); empty extents need no scratch. |

The two scratch arrays must be disjoint from one another, both rasters,
uniforms and request storage. For an empty extent, pass NULL/zero for scratch.
The source is limited to the exact half-pixel texture range
[`FVM_PBJ_TEXTURE_MAX_EXTENT`](../include/flashvm/pbj_texture.h#L13) on each axis.

## Request fields

| Field | Meaning |
| --- | --- |
| plan | Compiled sampled plan, output arity 3 or 4, kept alive by caller. |
| input, input_count | Exact numeric cells in plan input order, including coordinate cells if present; count equals plan arity. NULL allowed only for zero count. |
| coordinate | Zero-based input position of two adjacent float XY cells to replace at every sample, or [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13). |
| source_index | Declared four-channel texture wire index (0–255). Select the intended source explicitly; it need not be the first declared texture. |
| extensions | Signed left, top, right, bottom pixel counts; positive expands, negative crops. |
| x, y | Signed pixel translation of the original source origin into destination. |
| transparent | Zero forces alpha 255, nonzero preserves output alpha for RGBA. RGB is always opaque. |
| extra, extra_opaque | Optional sampler and its state for all other declared textures; mandatory if more than one texture is declared and the output is nonempty. The caller chooses their border policy. |
| poll, poll_opaque | Optional per-output-sample work/cancellation callback and state. |

The source texture uses the same [ZERO edge policy](FVM_PBJ_TEXTURE_SAMPLE.md)
as the finite CPU ShaderFilter profile. Sample centers begin at
(0.5 − leftExtension, 0.5 − topExtension); the two step sizes are one pixel.
The entire positive grid is computed even if some or all samples are
offscreen. No target access from callbacks: they may only change their own
state, not the plan, uniforms, buffers or request.

## Result, ownership, work and errors

- [FVM_OK](../include/flashvm/flashvm.h#L44): the visible result is published, or the extent is empty.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): incorrect layout, input count, coordinate cells,
  scratch capacity or missing additional texture binding.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): output arity outside RGB/RGBA, non-RGBA primary texture,
  or primary texture axis beyond the finite texture profile.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): extended-grid or scratch-size arithmetic overflow.
  No allocation is attempted here.
- Other statuses from the PBJ plan, texture sampling or poll are returned.

On error, destination bytes (including alignment padding) remain unchanged.
Scratch may contain a snapshot or a partial grid. A valid empty extent
skips scratch and callbacks; it does not evaluate uniform values or
additional texture bindings. No default callback or implicit input
coercion. The poll is called before each output sample with absolute
completed count and full total; source snapshot and final conversion are
synchronous. The caller budgets their memory/work and must prevent concurrent
image, input and scratch mutation. A plan may be reused with independent
storage. No allocation, blocking operation, ownership transfer or VM access
during this call; it supports C90/C++98 clients and is independent of
platform and renderer. Construct and release the plan separately.

## Tutorial and related entries

The [native tutorial](../examples/embedding/pbj_filter_render/main.c)
builds a nearest-sampling PBJ plan from handwritten wire instructions,
expands a single RGBA pixel left/right, and prints transparent–source–transparent
with unmodified row padding. [Implementation](../src/capi/pbj_filter_render.c)
and [regression](../tests/pbj_filter_render.c) exercise in-place aliasing,
extra texture sampling and late cancellation.

Related: [fvm_pbj_number_plan_create](PBJ_NUMBER_PLAN.md),
[fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.md),
[fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.md).
This is a native raster service. The managed display-list ShaderFilter
assignment and managed snapshot remain open; the [native layer replay adapter](PBJ_SHADER_LAYER.md) uses this service.

[Detached extra texture binding set](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) provides the callback without managed state.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `FVM_PBJ_TEXTURE_MAX_EXTENT` | macro / define | [include/flashvm/pbj_texture.h:13](../include/flashvm/pbj_texture.h#L13) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
