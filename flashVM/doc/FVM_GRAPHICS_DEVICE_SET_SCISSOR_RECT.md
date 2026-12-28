# fvm_graphics_device_set_scissor_rect

[Русский](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.ru.md) · [Pipeline state](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_scissor_rect(FVM_GraphicsDevice *device,
    int enabled, double x, double y, double width, double height);
```

Edit only the scissor in the configured live device. enabled=0 disables
scissor and ignores coordinates. enabled=1 requires finite inputs. Positive
extents round left/top down and right/bottom up, clipped to the backbuffer
before integer conversion. Empty, negative-extent or disjoint bounds produce
the enabled all-zero rectangle, which suppresses sampling. Oversized finite
endpoints are saturated safely. Other enabled flags or nonfinite inputs
reject with [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Providers can explicitly reject empty
scissor if unsupported; the previous whole state is preserved.
The original pipeline table size and callback contract stay unchanged.

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_scissor_rect` | function | [include/flashvm/graphics_device.h:397](../include/flashvm/graphics_device.h#L397) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:57](../src/capi/graphics_device_internal.h#L57) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
