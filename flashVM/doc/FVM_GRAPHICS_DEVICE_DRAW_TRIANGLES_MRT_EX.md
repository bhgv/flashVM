# fvm_graphics_device_draw_triangles_mrt_ex

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.ru.md) · [AGAL2](GRAPHICS_AGAL2.md#mrt-msaa-02827) · [C90](../include/flashvm/graphics_render_mrt_ex.h)

Since 0.2827, library flashvm can render multiple levels in one transaction.
Built-in reference device with optional GLES acceleration, outside constrained mode and any texture scope. Synchronous
owner thread. Caller memory is disjoint and borrowed until return. No callback
reentry or concurrent mutation.

## Syntax

```c
#include <flashvm/graphics_render_mrt_ex.h>
FVM_Result fvm_graphics_device_draw_triangles_mrt_ex(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, const FVM_GraphicsMrtOptions *options,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state);
```

## Parameters and results

- device, attachments, indices, first_index (elements), count (triangles),
  pipeline, stencil, work and work_state follow the [MRT contract](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md).
  Distinct live textures must have equal selected dimensions. oc0 is mandatory
  and attached slots must match the shader output mask exactly.
- NULL options selects the existing behavior. Otherwise zero the record, set
  exact struct_size and choose samples N from 1/2/4/8. Bits of overrides select
  attached slots with independent blend and color_mask. Other slots inherit
  the pipeline. Unused fields must be zero.
- For N > 1 color[i].samples may point to a writable array with sample_bytes
  exactly P × N × B for P pixels and B=4 (RGBA8) or B=8 (finite RGBA16F LE).
  Store rows top first, consecutive samples per pixel. Set load_samples=1 to
  import initialized samples or 0 to expand each resolved texture pixel.
  Success saves samples to the array. Without an array specify NULL, zero
  bytes and load_samples=0.
- depth is shared initialized D24S8 in the same order, depth_bytes exactly
  4PN. Omit with NULL and 0 if all relevant tests and writes are disabled.
  Aggregate MSAA scratch is capped at 256 MiB including sample arrays, resolved
  colors and depth. Work includes copies plus import and resolve per sample
  of each color attachment.
- [FVM_OK](../include/flashvm/flashvm.h#L44) publishes all levels, arrays and depth. Zero triangles validate
  records and ranges without reading arrays. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad
  fields, sizes, nonfinite sample data, feedback or half overflow.
  [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for unavailable modes, mismatched shader mask or exhausted
  work limit. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for budget or allocation failure. [FVM_ERROR](../include/flashvm/flashvm.h#L45) on
  device loss. Callback failures propagate. Every error preserves all outputs.

## Example

With targets and the matching shader ready, write red only in oc0 while other
outputs inherit default pipeline state. Include string.h for memset.

```c
FVM_GraphicsMrtOptions opts;
memset(&opts, 0, sizeof(opts));
opts.struct_size = sizeof(opts);
opts.samples = 4;
opts.overrides = 1U;
opts.color[0].color_mask = FVM_GRAPHICS_WRITE_RED;
opts.color[0].blend = FVM_GRAPHICS_BLEND_REPLACE;
status = fvm_graphics_device_draw_triangles_mrt_ex(device, &targets, &opts,
    indices, 0, 1, NULL, NULL, NULL, 0, NULL, NULL);
```

[Reuse and rollback test](../tests/graphics_half_mrt_msaa.inc) ·
[Transaction](../src/capi/graphics_draw_mrt.inc) · [Samples](../src/capi/graphics_mrt_samples.inc)

From 0.2963, single-sample RGBA8 can use [indexed GLES masks and blending](STAGE3D_GLES.md#gles-indexed-mrt-02963). Missing capabilities or unsupported state use CPU without changing the contract.

From 0.2965 [finite half targets](STAGE3D_GLES.md#gles-half-mrt-02965) with one sample can use GLES for proven direct replace constants and exact binary16 packing. Other cases select reference CPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_BLEND_REPLACE` | enum constant | [include/flashvm/graphics_device.h:311](../include/flashvm/graphics_device.h#L311) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `FVM_GRAPHICS_WRITE_RED` | macro / define | [include/flashvm/graphics_device.h:263](../include/flashvm/graphics_device.h#L263) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsMrtAttachments2` | struct | [include/flashvm/graphics_render_mrt.h:28](../include/flashvm/graphics_render_mrt.h#L28) |
| `FVM_GraphicsMrtOptions` | struct | [include/flashvm/graphics_render_mrt_ex.h:31](../include/flashvm/graphics_render_mrt_ex.h#L31) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
