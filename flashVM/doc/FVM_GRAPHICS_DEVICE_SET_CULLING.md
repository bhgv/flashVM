# fvm_graphics_device_set_culling

[Русский](FVM_GRAPHICS_DEVICE_SET_CULLING.ru.md) · [Pipeline state](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_culling(FVM_GraphicsDevice *device, FVM_GraphicsCull cull);
```

In a configured live device, edit only culling in the canonical snapshot,
starting with defaults if no prior state. NONE, FRONT, BACK and
FRONT_AND_BACK (all faces) are admitted; other selectors reject with
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). The provider may reject unsupported new values;
the old snapshot remains intact. No draw or present is implied.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_culling` | function | [include/flashvm/graphics_device.h:404](../include/flashvm/graphics_device.h#L404) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:281](../include/flashvm/graphics_device.h#L281) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
