# fvm_graphics_device_clear

[English](FVM_GRAPHICS_DEVICE_CLEAR.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Очистить активную цель, не front.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное активное устройство. color: четыре 8-битных канала с прямой альфой, передаются по значению. Front не изменяется.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null, [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере/без настройки, отказ провайдера.

[Объявление](../include/flashvm/graphics_device.h#L134).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:134](../include/flashvm/graphics_device.h#L134) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
