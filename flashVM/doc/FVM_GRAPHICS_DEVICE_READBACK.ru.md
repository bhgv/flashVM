# fvm_graphics_device_readback

[English](FVM_GRAPHICS_DEVICE_READBACK.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Скопировать показанную front-поверхность в память хоста.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное устройство. pixels: записываемый буфер. capacity: не менее width*height*4 байт; копируется ровно этот объём RGBA8 сверху вниз с прямой альфой. Владение не передаётся.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK; FVM_INVALID_ARGUMENT для null/короткого буфера; FVM_ERROR при потере/без настройки; при ошибке провайдер обязан сохранить выход.

[Объявление](../include/flashvm/graphics_device.h#L144).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_readback` | function | [include/flashvm/graphics_device.h:144](../include/flashvm/graphics_device.h#L144) |
<!-- source-links:end -->
