# fvm_graphics_device_draw_triangles

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.ru.md) · [Concept](GRAPHICS_DRAW.md) ·
[Example](../examples/embedding/graphics_draw/README.md)

## Syntax

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_draw_triangles(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count);
```

Owner-thread synchronous draw; indices is a live device-local INDEX_U16 buffer.
first_index is the zero-based index position; count is the number of triangles
(three indices each), not the number of indices. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects
invalid token or range. If count is zero, only the surface/token/range are
validated: no shader or provider callbacks. For nonempty work an admitted
selected AGAL pair and all required bound vertex attributes must be available.
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) signals missing program or attribute bindings, while [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48)
signals unavailable provider read/replace capabilities, depth state without an attachment or work cap.
Other provider, device, arithmetic, and allocation errors propagate.
[FVM_OK](../include/flashvm/flashvm.h#L44) means back was updated (or zero work); only explicit
[fvm_graphics_device_present](FVM_GRAPHICS_DEVICE_PRESENT.md) publishes front.
The entire color and optional D24S8 draw rolls back on failure, no partial triangle prefix is exposed.
See [reference conventions and limits](GRAPHICS_DRAW.md).

Texture bindings are checked before any nonempty draw; [tex](GRAPHICS_AGAL_TEXTURE.md) adds a conservative read cost to the work budget and a per-draw limit.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles` | function | [include/flashvm/graphics_draw.h:71](../include/flashvm/graphics_draw.h#L71) |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:139](../include/flashvm/graphics_device.h#L139) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
