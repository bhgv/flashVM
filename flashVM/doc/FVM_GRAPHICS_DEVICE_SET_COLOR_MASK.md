# fvm_graphics_device_set_color_mask

[Русский](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.ru.md) · [Pipeline state](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_color_mask(FVM_GraphicsDevice *device, unsigned int mask);
```

Edit only the RGBA bit mask in the configured live device's canonical state.
[FVM_GRAPHICS_WRITE_RED](../include/flashvm/graphics_device.h#L236) / GREEN / BLUE / ALPHA (bits 0..3) select written
channels; zero is a valid no-write mask. Other bits reject.
The callback must accept the full canonical state before publication.
On failure no field changes. No surface mutation or implicit present.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_color_mask` | function | [include/flashvm/graphics_device.h:378](../include/flashvm/graphics_device.h#L378) |
| `FVM_GRAPHICS_WRITE_RED` | macro / define | [include/flashvm/graphics_device.h:236](../include/flashvm/graphics_device.h#L236) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
