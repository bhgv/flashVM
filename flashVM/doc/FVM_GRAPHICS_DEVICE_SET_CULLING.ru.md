# fvm_graphics_device_set_culling

[English](FVM_GRAPHICS_DEVICE_SET_CULLING.md) · [Состояние pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_culling(FVM_GraphicsDevice *device, FVM_GraphicsCull cull);
```

На живом настроенном устройстве изменить только culling в каноническом
снимке; при отсутствии снимка взять значения по умолчанию. Допустимы NONE,
FRONT, BACK, FRONT_AND_BACK (все грани); прочие — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
Провайдер может отклонить неподдерживаемые новые значения; прежний снимок
сохраняется. Нет рисования или present.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_culling` | function | [include/flashvm/graphics_device.h:377](../include/flashvm/graphics_device.h#L377) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:254](../include/flashvm/graphics_device.h#L254) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:57](../src/capi/graphics_device_internal.h#L57) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
