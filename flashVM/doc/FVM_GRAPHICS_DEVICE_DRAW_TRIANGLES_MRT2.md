# fvm_graphics_device_draw_triangles_mrt2

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#mrt-draw-02817) · [Source / Исходник](../src/capi/graphics_draw_mrt.inc)

```c
#include <flashvm/graphics_render_mrt.h>
FVM_Result fvm_graphics_device_draw_triangles_mrt2(
    FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 *attachments,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state);
```

## Purpose

Draw an indexed triangle range into the selected independent RGBA8/RGBA16F levels using
one bound AGAL fragment evaluation per raster sample. Available since 0.2817,
C89 header and linked FlashVM library. No GPU or AVM2 API admission.

## Parameters

- device: live built-in CPU device, owner thread, no active texture scope or constrained profile.
- attachments: exact-size [FVM_GraphicsMrtAttachments2](../include/flashvm/graphics_render_mrt.h#L28); color[0] mandatory; color[1..3] optional (zero owner, token, face and level for an empty slot). Distinct live same-device RGBA8 or RGBA16F textures (half since 0.2823), equal selected width/height; face 0 for 2D or 0..5 for cube; level in allocated mip range. Mask exactly matches ready bound shader outputs.
- indices: live typed index buffer; first_index is an element index, count is the number of triangles.
- pipeline: valid target-sized pipeline; NULL selects normal viewport, replace, all color channels, no depth test/write. All attachments use the same fixed state, each blending with its own destination in the original format. Since 0.2825 half levels support [all factor pairs and SOURCE_OVER](GRAPHICS_AGAL2.md#half-blend-02825) with both opacities in [0,1] for SOURCE_OVER. Enabled finite channels in [-65504,65504] round to nearest binary16, ties to even. Masked words are preserved; exact computed zero becomes +0.
- stencil: optional valid exact-size two-sided state; NULL selects ALWAYS/KEEP/default masks. Requires non-null depth if supplied.
- depth: optional writable initialized caller D24S8, little-endian D24 + S8, top row first; depth_bytes exactly width*height*4, or both zero/null for absent depth. Depth tests/writes require depth.
- work and work_state: optional existing synchronous [FVM_GraphicsDrawWork](../include/flashvm/graphics_draw.h#L88) accounting callback and borrowed state. Callback must not re-enter/mutate device or caller records. Copies charged per target, established raster and shader budgets enforced.

## Return

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes all target levels and depth together; zero triangles checks
attachments, state and index range without requiring a bound program. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47)
for malformed records, duplicate/stale/foreign handles, mismatched dimensions, feedback,
bad depth size or index range, invalid source-over opacity or out-of-range half color. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for non-CPU/constrained/active scope,
unsupported texture encoding, unmatched output mask, depth state without depth or
exhausted work cap. [FVM_ERROR](../include/flashvm/flashvm.h#L45) for lost/unready state; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for scratch
allocation failure; evaluation/callback failures propagate. All failures preserve
every target, residency and caller depth. No implicit clear, present, mip generation
or persistent scratch; no aliasing or concurrent access.

## Example

```c
FVM_GraphicsMrtAttachments2 targets;
memset(&targets, 0, sizeof(targets));
targets.struct_size = sizeof(targets);
targets.color[0].texture = color;
targets.color[1].texture = normal;
/* Bound shader writes oc0 and oc1. / Шейдер пишет oc0 и oc1. */
status = fvm_graphics_device_draw_triangles_mrt2(device, &targets, indices,
    0, 1, NULL, NULL, NULL, 0, NULL, NULL);
```

[Full executable example](../tests/graphics_program_agal2_mrt_draw.c).

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) — 0.2827, independent blend/masks and optional retained MSAA sample arrays.

The built-in reference device retains CPU storage; from 0.2961 eligible single-sample RGBA8 MRT draws may use the [GLES adapter](STAGE3D_GLES.md#native-rgba8-mrt-02961) when attached. All other states use the reference path.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_mrt2` | function | [include/flashvm/graphics_render_mrt.h:65](../include/flashvm/graphics_render_mrt.h#L65) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsMrtAttachments2` | struct | [include/flashvm/graphics_render_mrt.h:28](../include/flashvm/graphics_render_mrt.h#L28) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
