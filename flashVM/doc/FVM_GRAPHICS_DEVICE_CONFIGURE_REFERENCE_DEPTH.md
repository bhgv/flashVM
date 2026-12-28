# fvm_graphics_device_configure_reference_depth

[Русский](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_DEPTH.ru.md) · [Concept](GRAPHICS_DEPTH.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_configure_reference_depth(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height);
```

Configure two color surfaces and one common D24S8 back attachment. Require a live device with the reference draw callbacks. Positive dimensions within the existing maximum; retained bytes increase by four per pixel in addition to two RGBA8 surfaces. Initialize depth to 1 and stencil to zero. Check common budget, allocate attachment, then call provider configure. Any failure retains the old surfaces, budget and pipeline. Ordinary configure releases D24S8.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure_reference_depth` | function | [include/flashvm/graphics_depth.h:27](../include/flashvm/graphics_depth.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
