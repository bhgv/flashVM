# fvm_graphics_device_draw_triangles_to_texture_depth

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.ru.md) · [Concept](GRAPHICS_RENDER_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_draw/README.md)

```c
#include <flashvm/graphics_render_texture_depth.h>
FVM_Result fvm_graphics_device_draw_triangles_to_texture_depth(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state);
```

Library: flashvm. Draw into the live texture's selected face and mip, with
an explicit caller-owned depth/stencil attachment. Geometry, AGAL, viewport,
sampler feedback, work and index-range validation match
[one-shot color draw](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.md).
The owner thread passes the active device, its local texture and INDEX_U16
token, zero-based face/mip and first index, triangle count, and optional
pipeline. Null pipeline selects full target defaults. Optional stencil
snapshot must have exact struct_size, valid face actions/comparisons and
reference/read/write masks in 0..255; null means ALWAYS/KEEP/default masks.

Depth is a nonnull writable initialized array: top row first, four bytes
per pixel of the selected mip: unsigned 24-bit normalized depth in little
endian followed by unsigned S8. Exact depth_bytes = mip width × height × 4.
No alias with other arguments. For depth one and S8 zero initialize each
pixel to `{255,255,255,0}`. Caller owns the array between invocations,
can clear it, retain it or release it. Do not mutate it from callbacks.
No device allocation is retained. The optional work function is synchronous,
forbids reentry and receives the same budget as color RTT plus two rounded
D24S8 copies. Null work means no external metering.

Validation before any callback. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47):
invalid token/range/face/level/state or exact depth size, feedback.
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): missing binding.
[FVM_ERROR](../include/flashvm/flashvm.h#L45): lost device or work/provider failure.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): missing provider read or work cap.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): scratch allocation failed.
Other callback errors propagate. On [FVM_OK](../include/flashvm/flashvm.h#L44),
color uploads atomically before D24S8 changes; if upload fails, caller depth
remains unchanged. Zero triangles validates arguments without reading or
drawing. No implicit clear, present, backbuffer mutation, retained storage
charge or GPU capability. See [exact C regression](../tests/graphics_render_texture_depth.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU half clear normalizes bytes, copy saturates to RGBA8. Exact half read and D24S8 sizes are independent.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_to_texture_depth` | function | [include/flashvm/graphics_render_texture_depth.h:36](../include/flashvm/graphics_render_texture_depth.h#L36) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
