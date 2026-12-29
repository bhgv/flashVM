# fvm_graphics_device_copy_render_target

[Русский](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.ru.md) · [Native target scope](GRAPHICS_RENDER_TARGET.md) · [AS3 capture](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_copy_render_target(FVM_GraphicsDevice *device,
    void *rgba, unsigned int width, unsigned int height, size_t stride,
    size_t capacity, int opaque);
```

Library: flashvm. Borrow the configured reference device on its owner thread. Borrow writable destination `rgba` for the duration of the call; no ownership transfer. `width` and `height` are positive destination pixels up to 4096; `stride` is bytes per destination row and must be at least width × 4; `capacity` must include the final complete row, (height − 1) × stride + width × 4. All arithmetic is checked before invoking the provider. `opaque` is 0 for straight RGBA8 copy or 1 to force alpha 255 in the copied rectangle.

Copy from active back color or selected 2D/cube face, mip zero. Clip from the top left to the intersection of source and destination; no stretching or conversion to premultiplied color. Preserve bytes outside that rectangle and row padding. A single bounded private source snapshot prevents a partial failed provider read from modifying the caller. The operation does not present, clear, change pipeline, D24S8, target selection, dimensions or counters. It does not expose a borrowed provider pointer. Provider read is synchronous; no guest reentry.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the complete clipped copy succeeded; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means null arguments, bad dimensions/stride/capacity or opaque flag; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) means lost/unconfigured; [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) means missing reference read callbacks; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) means snapshot allocation failure. Other provider errors propagate without destination modification.

[Source regression](../tests/graphics_render_target.c) exercises clipped copies, alpha, padding, invalid capacity and isolation from the published front. Use [active extent](FVM_GRAPHICS_DEVICE_RENDER_SIZE.md) for sizing and [front readback](FVM_GRAPHICS_DEVICE_READBACK.md) for the already presented image. [Implementation](../src/capi/graphics_target_copy.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU half clear normalizes bytes, copy saturates to RGBA8. Exact half read and D24S8 sizes are independent.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_copy_render_target` | function | [include/flashvm/graphics_target.h:70](../include/flashvm/graphics_target.h#L70) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
