# fvm_graphics_device_render_size

[English](FVM_GRAPHICS_DEVICE_RENDER_SIZE.md) · [Область цели](GRAPHICS_RENDER_TARGET.ru.md) · [Пример](../examples/embedding/graphics_draw/README.ru.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_render_size(const FVM_GraphicsDevice *device,
    unsigned int *width, unsigned int *height);
```

Библиотека: flashvm. Заимствует настроенное устройство потока владельца, два разных записываемых указателя `width` и `height`. Возвращает полные размеры активной цели в пикселях (backbuffer или mip 0 выбранной грани), независимо от viewport и scissor. Не меняет устройство и не вызывает провайдер. [`FVM_OK`](../include/flashvm/flashvm.h#L44) — оба результата записаны; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — null или совпадение указателей; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) — устройство потеряно или не настроено. При ошибке оба результата неизменны. Нет блокирующего I/O. Размеры front для readback по-прежнему даёт [fvm_graphics_device_info](FVM_GRAPHICS_DEVICE_INFO.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:121](../include/flashvm/graphics_device.h#L121) |
| `fvm_graphics_device_render_size` | function | [include/flashvm/graphics_target.h:54](../include/flashvm/graphics_target.h#L54) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
