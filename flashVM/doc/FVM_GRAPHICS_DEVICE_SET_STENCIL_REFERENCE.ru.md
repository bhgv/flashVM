# fvm_graphics_device_set_stencil_reference

[English](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.md) · [Модель stencil](GRAPHICS_STENCIL.ru.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_reference(FVM_GraphicsDevice *device,
    unsigned int reference, unsigned int read_mask, unsigned int write_mask);
```

Синхронно в потоке владельца. Три значения в диапазоне 0..255 включительно;
нативный вызов с большим значением возвращает INVALID_ARGUMENT без изменения.
Маски влияют только на draw, clear поверхности их игнорирует.
Настройка сбрасывает reference в ноль и маски в 255. Один reference не включает
stencil. OK при успехе, ERROR при lost/ненастроенном устройстве, UNSUPPORTED
без D24S8, INVALID_ARGUMENT при null/выходе за диапазон.
См. [действия граней](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:47](../include/flashvm/graphics_stencil.h#L47) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
