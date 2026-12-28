# fvm_graphics_device_lose

[English](FVM_GRAPHICS_DEVICE_LOSE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Явно потерять контекст и аннулировать все ресурсы.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_lose(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: живой владелец. Освобождает каждый буфер, обе поверхности, затем callback lose. Размеры и логические байты нулевые; последовательность токенов не откатывается. Повторная потеря — no-op.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null. Callback освобождения не возвращают ошибок по договору.

[Объявление](../include/flashvm/graphics_device.h#L170).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:170](../include/flashvm/graphics_device.h#L170) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
