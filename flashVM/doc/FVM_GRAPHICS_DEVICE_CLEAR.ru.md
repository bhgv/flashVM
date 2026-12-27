# fvm_graphics_device_clear

[English](FVM_GRAPHICS_DEVICE_CLEAR.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Очистить только back-изображение.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное активное устройство. color: четыре 8-битных канала с прямой альфой, передаются по значению. Front не изменяется.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT для null, FVM_ERROR при потере/без настройки, отказ провайдера.

[Объявление](../include/flashvm/graphics_device.h#L134).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:134](../include/flashvm/graphics_device.h#L134) |
<!-- source-links:end -->
