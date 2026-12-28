# fvm_graphics_device_set_color_mask

[English](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.md) · [Состояние pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_color_mask(FVM_GraphicsDevice *device, unsigned int mask);
```

Изменить только маску RGBA живого настроенного устройства.
[FVM_GRAPHICS_WRITE_RED](../include/flashvm/graphics_device.h#L236) / GREEN / BLUE / ALPHA (биты 0..3) выбирают
записываемые каналы; ноль допустим. Прочие биты отклоняются.
До публикации callback должен принять полное каноническое состояние.
При отказе поля не меняются. Нет изменения поверхности и неявного present.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_color_mask` | function | [include/flashvm/graphics_device.h:378](../include/flashvm/graphics_device.h#L378) |
| `FVM_GRAPHICS_WRITE_RED` | macro / define | [include/flashvm/graphics_device.h:236](../include/flashvm/graphics_device.h#L236) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
