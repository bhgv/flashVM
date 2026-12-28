# fvm_graphics_device_configure

[English](FVM_GRAPHICS_DEVICE_CONFIGURE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Атомарно заменить back- и front-изображения.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device, unsigned int width, unsigned int height);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: активное устройство. width/height: положительные пиксели, не более 4096 по каждой стороне. Каждое изображение — плотный RGBA8; 8*width*height логических байт на пару. Буферы остаются живы. При успешной настройке только цвета освобождается [D24S8 attachment](GRAPHICS_DEPTH.ru.md).

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном размере/null; [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) сверх бюджета; отказ провайдера сохраняет прежнее состояние.

[Объявление](../include/flashvm/graphics_device.h#L128).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:128](../include/flashvm/graphics_device.h#L128) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
