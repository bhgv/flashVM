# fvm_graphics_device_present

[English](FVM_GRAPHICS_DEVICE_PRESENT.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Опубликовать back-изображение для readback.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное активное устройство. Синхронный вызов; CPU-провайдер сохраняет back. present_id растёт только при успехе, переход 4294967295 к 1; счётчик показов за время жизни устройства.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null, [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере/без настройки, отказ провайдера.

[Объявление](../include/flashvm/graphics_device.h#L139).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:139](../include/flashvm/graphics_device.h#L139) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:57](../src/capi/graphics_device_internal.h#L57) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
