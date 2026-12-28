# fvm_graphics_device_restore

[English](FVM_GRAPHICS_DEVICE_RESTORE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Восстановить пустой графический контекст.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_restore(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: живой владелец. У потерянного вызывается restore; успех снимает lost, поверхности и буферы не возвращаются. У активного no-op. Повторно configure до clear/present/readback.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) или [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null; отказ провайдера оставляет lost.

[Объявление](../include/flashvm/graphics_device.h#L175).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_restore` | function | [include/flashvm/graphics_device.h:175](../include/flashvm/graphics_device.h#L175) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
