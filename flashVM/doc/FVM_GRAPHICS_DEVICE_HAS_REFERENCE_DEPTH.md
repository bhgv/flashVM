# fvm_graphics_device_has_reference_depth

[Русский](FVM_GRAPHICS_DEVICE_HAS_REFERENCE_DEPTH.ru.md) · [Concept](GRAPHICS_DEPTH.md)

```c
#include <flashvm/graphics_depth.h>
int fvm_graphics_device_has_reference_depth(const FVM_GraphicsDevice *device);
```

Return nonzero only for a live device with its configured common D24S8 attachment. Null, unconfigured, lost and ordinary color-only devices return zero. No callbacks and no ownership transfer.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_has_reference_depth` | function | [include/flashvm/graphics_depth.h:33](../include/flashvm/graphics_depth.h#L33) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
<!-- source-links:end -->
