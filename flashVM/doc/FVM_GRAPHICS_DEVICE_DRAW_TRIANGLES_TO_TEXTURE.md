# fvm_graphics_device_draw_triangles_to_texture

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.ru.md) · [Contract](GRAPHICS_RENDER_TEXTURE.md) · [Example](../examples/embedding/graphics_draw/README.md)

```c
#include "flashvm/graphics_draw.h"
FVM_Result fvm_graphics_device_draw_triangles_to_texture(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    FVM_GraphicsDrawWork work, void *work_state);
```

- device: live owner-thread device, borrowed. A configured backbuffer is not required.
- texture: live local 2D or cube RGBA8/RGBA16F texture token, not retained by this call.
- face, level: zero-based face and mip; both must exist.
- indices: live INDEX_U16 buffer of this device; first_index is an index offset and count a triangle count (three consecutive indices each).
- pipeline: null for full target defaults, otherwise exact-size caller state validated for mip width/height; no depth test/write; no stencil.
- work and work_state: optional synchronous callback and borrowed context. No reentry, changing resources or owner state during draw. Positive units as in [counted draw](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.md).

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes a complete rendered mip or validates zero triangles with no callbacks. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid inputs, stale/foreign token, range, pipeline or feedback; [FVM_ERROR](../include/flashvm/flashvm.h#L45) lost device; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) missing program/required binding; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) absent read, depth or work limits; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for scratch allocation. Callback/provider failures propagate unchanged. No partial upload on error. Back/front, present_id, pipeline, other mips and faces remain unchanged. No implicit present and no persistent render-target state. Caller may subsequently bind target as shader input. GPU/MSAA/RTT depth are unsupported.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU only. The output texture retains its own physical format.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_to_texture` | function | [include/flashvm/graphics_draw.h:108](../include/flashvm/graphics_draw.h#L108) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
