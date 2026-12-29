# fvm_graphics_device_clear_reference

[Русский](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md) · [Concept](GRAPHICS_DEPTH.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_clear_reference(FVM_GraphicsDevice *device,
    unsigned int mask, FVM_RasterColor color, double depth, unsigned int stencil);
```

Select COLOR=1, DEPTH=2, STENCIL=4; zero is a validated no-op. Unknown bits, selected depth outside [0,1] or NaN, selected stencil above 255 reject before mutation. Selected absent auxiliary attachment returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). First clear selected back color through its provider; only on success write selected common auxiliary lanes. Unselected lanes, front image and present_id stay unchanged. No draw-state masks apply.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU half clear normalizes bytes, copy saturates to RGBA8. Exact half read and D24S8 sizes are independent.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
