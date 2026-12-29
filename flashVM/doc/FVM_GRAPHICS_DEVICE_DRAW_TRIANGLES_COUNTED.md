# fvm_graphics_device_draw_triangles_counted

[Русский](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.ru.md) ·
[Unmetered host form](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.md)

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_draw_triangles_counted(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state);
```

Same submission and transactional contract as the unmetered entry, with
optional synchronous work callback. The callback receives positive work
units: two rounded-up RGBA8 surface-copy charges in units of 4096 bytes, plus
two such charges for attached D24S8, then one per
original triangle and one per bounding-box sample (in row batches).
For null callback, only the native caps apply. Non-OK aborts the entire
submission and propagates the callback result. Zero triangles make no
callback. Callback state is borrowed, must not re-enter VM/device code
or change submission inputs. AS3 uses this entry with its current
execution budget and worker cancellation.

Texture bindings are checked before any nonempty draw; [tex](GRAPHICS_AGAL_TEXTURE.md) adds a conservative read cost to the work budget and a per-draw limit.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

Since 0.2807, pairs containing AGAL2 also charge one conservative unit per
static token per vertex/fragment evaluation; existing helper units remain
charged once. The combined hard cap of 16,777,216 record visits per draw
applies even without a callback. See [AGAL2 draw work](GRAPHICS_AGAL2.md#draw-work-02807).
Pure AGAL1 pairs preserve their previous totals.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:90](../include/flashvm/graphics_draw.h#L90) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
