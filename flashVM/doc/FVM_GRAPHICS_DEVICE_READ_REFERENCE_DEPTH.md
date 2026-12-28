# fvm_graphics_device_read_reference_depth

[Русский](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md) · [Concept](GRAPHICS_DEPTH.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_read_reference_depth(const FVM_GraphicsDevice *device,
    void *out, size_t capacity);
```

Copy current active target D24S8 to caller storage, four bytes per sample, top row first in pixel-major sample order. First three bytes are little-endian rounded unorm depth, then stencil. Require capacity at least width*height*4 times the [active sample count](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md); missing attachment is [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Errors preserve output. Owner thread synchronous; no front attachment or presentation.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
